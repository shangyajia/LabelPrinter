#include "HttpService.h"
#include <QTimer>
#include <QNetworkAccessManager>
#include <QEventLoop>
#include <QNetworkReply>
#include <QUrlQuery>

#include "Config/Config.h"

#pragma execution_character_set("utf-8")

namespace
{
// LabelServer 地址：环境变量 LABEL_SERVER_HOST（兼容 DB_IP）> cfg.ini
// 兼容 host、host:port、带 http(s):// 前缀或误带尾部空白/斜杠的写法，避免拼出非法请求头
QString baseUrl()
{
	QString host = QString::fromUtf8(Config::serverHost.c_str()).trimmed();
	if (host.startsWith("http://", Qt::CaseInsensitive))
		host.remove(0, 7);
	else if (host.startsWith("https://", Qt::CaseInsensitive))
		host.remove(0, 8);
	while (host.endsWith('/'))
		host.chop(1);

	int port = Config::srvPort;
	const int colon = host.lastIndexOf(':');
	if (colon > 0 && host.indexOf(':') == colon)
	{
		bool ok = false;
		const int parsedPort = host.mid(colon + 1).toInt(&ok);
		if (ok && parsedPort > 0 && parsedPort <= 65535)
		{
			port = parsedPort;
			host = host.left(colon);
		}
	}
	return QString("http://%1:%2").arg(host).arg(port);
}

// 服务端全站鉴权(LABEL_AUTH_TOKEN)，GET/POST 均需携带；token 从 Config.h 读取（已 gitignore）
static QByteArray kAuthToken()
{
	return QByteArray("Bearer ") + QByteArray::fromStdString(Config::authToken);
}
} // namespace

HttpService::HttpService(QObject* parent) : QObject(parent) {}

QByteArray HttpService::genLabel(const QString& userId, const QString& woId, const QString& packageType, int batchQty,
                                 const QString& prodDate, QString& err)
{
	QUrl url(baseUrl() + "/genLabel");
	QUrlQuery query;
	query.addQueryItem("UserId", userId);
	query.addQueryItem("WoId", woId);
	query.addQueryItem("PackageType", packageType);
	query.addQueryItem("BatchQty", QString::number(batchQty));
	query.addQueryItem("ProdDate", prodDate);

	// 参数放 POST body（form-urlencoded），工单号等敏感信息不再出现在 URL 中
	return _doPost(url, query.toString(QUrl::FullyEncoded).toUtf8(), err);
}

QByteArray HttpService::getOpenWoPO(const QString& oriLineId, QString& err)
{
	QUrl url(baseUrl() + "/openWoPO");
	QUrlQuery query;
	query.addQueryItem("OriLineId", oriLineId);
	url.setQuery(query);
	return _doGet(url, err);
}

QByteArray HttpService::genOPenWoList(const QString& oriLineId, const QString& customerPo, QString& err)
{
	QUrl url(baseUrl() + "/openWoList");
	QUrlQuery query;
	query.addQueryItem("OriLineId", oriLineId);
	query.addQueryItem("CustomerPo", customerPo);
	url.setQuery(query);

	return _doGet(url, err);
}

QByteArray HttpService::getUserPermission(const QString& userId, const QString& pwd, QString& err)
{
	QUrl url(baseUrl() + "/userPwd");
	QUrlQuery query;
	query.addQueryItem("userId", userId);
	query.addQueryItem("pwd", pwd);

	// 账号密码放 POST body（form-urlencoded），避免 URL/请求头中出现特殊字符导致解析失败，也避免密码进入访问日志
	return _doPost(url, query.toString(QUrl::FullyEncoded).toUtf8(), err);
}

QByteArray HttpService::getLabelField(QString& err)
{
	QUrl url(baseUrl() + "/labelField");
	return _doGet(url, err);
}

QByteArray HttpService::getPkgType(QString& err)
{
	QUrl url(baseUrl() + "/pkgType");
	return _doGet(url, err);
}

QByteArray HttpService::getAllCustomerPOL(QString& err)
{
	QUrl url(baseUrl() + "/labelFmtCustomerPOL");
	return _doGet(url, err);
}

QByteArray HttpService::getLabelFmt(const QString& customerCode, const QString& pol, const QString& labelType,
                                    QString& err)
{
	QUrl url(baseUrl() + "/labelFmt");
	QUrlQuery query;
	query.addQueryItem("customerCode", customerCode);
	query.addQueryItem("pol", pol);
	query.addQueryItem("labelType", labelType);
	url.setQuery(query);

	return _doGet(url, err);
}

bool HttpService::saveLabelFmt(const LabelFmt& fmt, QString& err)
{
	QUrl url(baseUrl() + "/insLabelFmt");
	QUrlQuery query;
	query.addQueryItem("customerCode", fmt.customerCode);
	query.addQueryItem("pol", fmt.pol);
	query.addQueryItem("labelType", fmt.labelType);
	query.addQueryItem("fmt", fmt.fmt);
	query.addQueryItem("lastModifyUser", fmt.lastModifyUser);
	query.addQueryItem("lastModifyTime", fmt.lastModifyTime);

	// 参数放 POST body（form-urlencoded），工单号等敏感信息不再出现在 URL 中
	const QByteArray byteArr = _doPost(url, query.toString(QUrl::FullyEncoded).toUtf8(), err);
	if (byteArr.isEmpty())
		return false;

	QJsonParseError parseErr;
	const QJsonDocument doc = QJsonDocument::fromJson(byteArr, &parseErr);
	if (QJsonParseError::NoError != parseErr.error || !doc.isObject())
	{
		if (err.isEmpty())
			err = QString("服务端返回内容无法解析：%1").arg(parseErr.errorString());
		return false;
	}

	const QJsonObject obj = doc.object();
	const int type = obj.value("type").toInt(-1);
	if (0 != type)
	{
		const QString msg = obj.value("message").toString();
		err = msg.isEmpty() ? QString("服务端返回失败（type=%1）").arg(type) : msg;
		return false;
	}
	return true;
}

QByteArray HttpService::getPrintRecord(const QString& woId, QString& err)
{
	QUrl url(baseUrl() + "/labelPrintRecordByWoId");
	QUrlQuery query;
	query.addQueryItem("woId", woId);
	url.setQuery(query);

	return _doGet(url, err);
}

QByteArray HttpService::getPrintRecordById(int id, QString& err)
{
	QUrl url(baseUrl() + "/labelPrintRecordById");
	QUrlQuery query;
	query.addQueryItem("id", QString::number(id));
	url.setQuery(query);

	return _doGet(url, err);
}

QByteArray HttpService::getPrintRecordByTrxGuid(const QString& trxGuid, QString& err)
{
	QUrl url(baseUrl() + "/getPrintRecordByTrxGuid");
	QUrlQuery query;
	query.addQueryItem("trxGuid", trxGuid);
	url.setQuery(query);

	return _doGet(url, err);
}

bool HttpService::savePrintRecord(const LabelPrintRecord& record, QString& err)
{
	QUrl url(baseUrl() + "/insPrintRecord");
	QUrlQuery query;
	query.addQueryItem("customerCode", record.customerCode);
	query.addQueryItem("label", record.label);
	query.addQueryItem("labelType", record.labelType);
	query.addQueryItem("lineId", record.lineId);
	query.addQueryItem("pol", record.pol);
	query.addQueryItem("trxGuid", record.trxGuid);
	query.addQueryItem("woID", record.woID);

	// 参数放 POST body（form-urlencoded），工单号等敏感信息不再出现在 URL 中
	const QByteArray byteArr = _doPost(url, query.toString(QUrl::FullyEncoded).toUtf8(), err);
	if (byteArr.isEmpty())
		return false;

	QJsonParseError parseErr;
	const QJsonDocument doc = QJsonDocument::fromJson(byteArr, &parseErr);
	if (QJsonParseError::NoError != parseErr.error || !doc.isObject())
	{
		if (err.isEmpty())
			err = QString("服务端返回内容无法解析：%1").arg(parseErr.errorString());
		return false;
	}

	const QJsonObject obj = doc.object();
	const int type = obj.value("type").toInt(-1);
	if (0 != type)
	{
		const QString msg = obj.value("message").toString();
		err = msg.isEmpty() ? QString("服务端返回失败（type=%1）").arg(type) : msg;
		return false;
	}
	return true;
}

QByteArray HttpService::_doGet(const QUrl& url, QString& error)
{
	QNetworkAccessManager manager;
	QNetworkRequest request(url);

	request.setRawHeader("Authorization", kAuthToken());
	request.setHeader(QNetworkRequest::ContentTypeHeader, "text/xml;charset=utf-8");

	return _execRequest(manager, manager.get(request), error);
}

QByteArray HttpService::_doPost(const QUrl& url, const QByteArray& body, QString& error)
{
	QNetworkAccessManager manager;
	QNetworkRequest request(url);
	request.setRawHeader("Authorization", kAuthToken());
	request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

	return _execRequest(manager, manager.post(request, body), error);
}

QByteArray HttpService::_execRequest(QNetworkAccessManager& manager, QNetworkReply* reply, QString& error)
{
	QByteArray byteArray;

	QTimer timer;
	timer.setInterval(Config::httpTimeoutMs);
	timer.setSingleShot(true);

	QEventLoop eventLoop;
	connect(&timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit);
	connect(&manager, &QNetworkAccessManager::finished, &eventLoop, &QEventLoop::quit);
	timer.start();
	eventLoop.exec();

	if (timer.isActive())
	{
		timer.stop();
		const auto err = reply->error();
		if (err != QNetworkReply::NoError)
		{
			error = reply->errorString();
		}
		else
		{
			byteArray = reply->readAll();
		}
		reply->deleteLater();
	}
	else
	{
		disconnect(&manager, &QNetworkAccessManager::finished, &eventLoop, &QEventLoop::quit);
		reply->abort();
		reply->deleteLater();
		error = QString("Timeout(%1ms)").arg(Config::httpTimeoutMs);
	}

	return byteArray;
}

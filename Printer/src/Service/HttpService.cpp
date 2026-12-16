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
	// 服务端地址跟随 cfg.ini 的 DB_IP，避免出现"数据库连新机、接口还打老机"
	QString baseUrl()
	{
		return QString("http://%1:%2").arg(QString::fromUtf8(Config::dbIP.c_str())).arg(Config::srvPort);
	}

	// 服务端全站鉴权(LABEL_AUTH_TOKEN)，GET/POST 均需携带；token 从 Config.h 读取（已 gitignore）
	static QByteArray kAuthToken()
	{
		return QByteArray("Bearer ") + QByteArray(Config::authToken);
	}
}

HttpService::HttpService(QObject* parent)
	:QObject(parent)
{

}

QByteArray HttpService::genLabel(const QString& userId,const QString& woId, const QString& packageType, int batchQty, const QString& prodDate, const QString& inputPn, QString& err)
{
	QUrl url(baseUrl() + "/genLabel");
	QUrlQuery query;
	query.addQueryItem("UserId", userId);
	query.addQueryItem("WoId", woId);
	query.addQueryItem("PackageType", packageType);
	query.addQueryItem("BatchQty", QString::number(batchQty));
	query.addQueryItem("ProdDate", prodDate);
	query.addQueryItem("InputPn", inputPn);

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


#pragma once
#include <QJsonObject>

#include <QObject>
#include <QJsonParseError>
#include <QJsonArray>

#include "Struct/LabelFmt.h"
#include "Struct/LabelPrintRecord.h"

class QNetworkAccessManager;
class QNetworkReply;

class HttpService : public QObject
{
	Q_OBJECT
public:
	HttpService(QObject* parent = nullptr);

	QByteArray genLabel(const QString& userId, const QString& woId, const QString& packageType, int batchQty,
	                    const QString& prodDate, QString& err);
	QByteArray getOpenWoPO(const QString& oriLineId, QString& err);
	QByteArray genOPenWoList(const QString& oriLineId, const QString& customerPo, QString& err);

	QByteArray getUserPermission(const QString& userId, const QString& pwd, QString& err);
	QByteArray getLabelField(QString& err);
	QByteArray getPkgType(QString& err);

	QByteArray getAllCustomerPOL(QString& err);
	QByteArray getLabelFmt(const QString& customerCode, const QString& pol, const QString& labelType, QString& err);
	bool saveLabelFmt(const LabelFmt& fmt, QString& err);

	QByteArray getPrintRecord(const QString& woId, QString& err);
	QByteArray getPrintRecordById(int id, QString& err);
	QByteArray getPrintRecordByTrxGuid(const QString& trxGuid, QString& err);
	bool savePrintRecord(const LabelPrintRecord& record, QString& err);

private:
	QByteArray _doGet(const QUrl& url, QString& error);
	/// @brief POST 请求，body 为 form-urlencoded 编码后的字节流
	QByteArray _doPost(const QUrl& url, const QByteArray& body, QString& error);
	/// @brief 等待 reply 完成（Config::httpTimeoutMs 超时），成功返回响应体，失败填充 error
	QByteArray _execRequest(QNetworkAccessManager& manager, QNetworkReply* reply, QString& error);
};

class HttpServiceHelper
{
public:
	static QJsonArray parse(const QByteArray& byteArr, QString& err)
	{
		QJsonParseError parseErr;
		const QJsonDocument doc = QJsonDocument::fromJson(byteArr, &parseErr);
		if (QJsonParseError::NoError != parseErr.error || !doc.isObject())
		{
			err = QString("服务端返回内容无法解析：%1").arg(parseErr.errorString());
			return QJsonArray();
		}

		const QJsonObject jsonObj = doc.object();

		const int type = jsonObj["type"].toInt(-1); // 缺字段按失败处理

		if (0 != type)
		{
			const QString msg = jsonObj["message"].toString();
			// message 为空时不能返回空串——上层把空串当成功，会出现"一张没打却提示成功"
			err = msg.isEmpty() ? QString("服务端返回失败（type=%1）").arg(type) : msg;
			return QJsonArray();
		}

		return jsonObj["data"].toArray();
	}
};
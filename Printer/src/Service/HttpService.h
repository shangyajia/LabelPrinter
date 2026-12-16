#pragma once
#include <QJsonObject>

#include <QObject>

class QNetworkAccessManager;
class QNetworkReply;

class HttpService:public QObject
{
	Q_OBJECT
public:
	HttpService(QObject* parent = nullptr);

	QByteArray genLabel(const QString& userId, const QString& woId, const QString& packageType,int batchQty,const QString& prodDate, const QString& inputPn, QString& err);
	QByteArray getOpenWoPO(const QString& oriLineId, QString& err);
	QByteArray genOPenWoList(const QString& oriLineId, const QString& customerPo, QString& err);

private:
	QByteArray _doGet(const QUrl& url,QString& error);
	/// @brief POST 请求，body 为 form-urlencoded 编码后的字节流
	QByteArray _doPost(const QUrl& url, const QByteArray& body, QString& error);
	/// @brief 等待 reply 完成（Config::httpTimeoutMs 超时），成功返回响应体，失败填充 error
	QByteArray _execRequest(QNetworkAccessManager& manager, QNetworkReply* reply, QString& error);
};

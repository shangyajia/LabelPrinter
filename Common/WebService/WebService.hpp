#pragma once
#include <QObject>

#include <QXmlStreamReader>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QEventLoop>
#include <QNetworkReply>

#include "Struct/WebservicePOJO.h"

#pragma execution_character_set("utf-8")

class WebService :public QObject
{
	Q_OBJECT

public:
	WebService()
	{
	}
	~WebService()
	{
	}

	bool request(const QString& url, const QString& body, const QString& input, QString& responseMsg)
	{
		bool ret = false;
		//std::string strJson;
		//iguana::to_json(pojo,strJson);

		QString postBody = body.arg(input);

		QByteArray postData = postBody.toUtf8();

		//Log::saveLog("WS Request:\n" + QString::fromStdString(strJson), Log::Level::ERR);

		QTimer timer;
		timer.setInterval(10000);
		timer.setSingleShot(true);

		QNetworkAccessManager* manager = new QNetworkAccessManager(this);

		QNetworkRequest request(url);
		request.setHeader(QNetworkRequest::ContentTypeHeader, "text/xml;charset=utf-8");
		request.setHeader(QNetworkRequest::ContentLengthHeader, QByteArray::number(postData.size()));
		QNetworkReply* replay = manager->post(request, postData);

		QEventLoop eventLoop;
		connect(&timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit);
		connect(manager, &QNetworkAccessManager::finished, &eventLoop, &QEventLoop::quit);
		timer.start();
		eventLoop.exec();

		if (timer.isActive())
		{
			timer.stop();
			auto err = replay->error();
			if (err != QNetworkReply::NoError)
			{
				responseMsg = replay->errorString();
				ret = false;
				replay->deleteLater();
			}
			else
			{
				responseMsg = replay->readAll();
				ret = true;
			}
		}
		else
		{
			disconnect(manager, &QNetworkAccessManager::finished, &eventLoop, &QEventLoop::quit);
			replay->abort();
			replay->deleteLater();
			responseMsg = "Timeout";
			ret = false;
		}
		manager->deleteLater();

		return ret;
	}

	static QString analysisResponseXml(const QByteArray& xml, const QString& resTag)
	{
		QString ret;
		QXmlStreamReader reader(xml);
		while (!reader.atEnd() && !reader.hasError())
		{
			reader.readNext();
			if (resTag == reader.name())
			{
				ret = reader.readElementText();
				break;
			}
		}
		return ret;
	}
};
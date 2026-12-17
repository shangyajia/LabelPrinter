#pragma once

#include <QObject>
#include <QUrl>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QFile>
#include <QFileInfo>

class HttpDownload : public QObject
{
	Q_OBJECT

public:
	~HttpDownload() = default;
	HttpDownload() : reply(nullptr), file(nullptr) { manager = new QNetworkAccessManager(this); }

	void startRequst(QUrl url, const QString& savePath)
	{
		// 创建QFile对象
		file = new QFile(savePath);
		if (!file->open(QIODevice::WriteOnly))
		{
			delete file;
			file = nullptr;
			return;
		}

		reply = manager->get(QNetworkRequest(url));
		connect(reply, &QNetworkReply::readyRead, this, &HttpDownload::httpReadyRead);
		connect(reply, &QNetworkReply::finished, this, &HttpDownload::httpFinished);

		connect(reply, &QNetworkReply::errorOccurred, this, [&](QNetworkReply::NetworkError) { emit downloadError(); });
	}

private:
	QNetworkAccessManager* manager;
	QNetworkReply* reply;
	QFile* file;

private slots:
	// 文件接收完成
	void httpFinished()
	{
		// 文件接收完成清理资源
		if (file)
		{
			file->close();
			delete file;
			file = nullptr;
		}
		// 销毁QNetworkReply对象
		reply->deleteLater();
		reply = nullptr;
		emit downloadFinished();
	}

	// 接收数据中
	void httpReadyRead()
	{
		// 将接收的数据写入文件
		if (file)
		{
			file->write(reply->readAll());
		}
	}

signals:
	void downloadFinished();
	void downloadError();
};
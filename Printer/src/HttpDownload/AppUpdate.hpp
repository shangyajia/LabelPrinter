#pragma once
#include <QTimer>
#include "HttpDownload.hpp"
#include "Utils.hpp"
#include <QSettings>
#include <QTextCodec>

class AppUpdate : public QObject
{
	Q_OBJECT

public:
	~AppUpdate() = default;
	AppUpdate() = default;

	int checkVer(const QString& ver, QUrl verUrl)
	{
		_localVer = ver;
		QFileInfo info(verUrl.path());
		// 解析URL文件名，以改文件名作为接收文件名
		_localVerFilePath = info.fileName();
		int nRet = _download(verUrl, Utils::resourcePath(_localVerFilePath));
		if (1 != nRet)
			return -1;

		return _checkVer() ? 1 : 0;
	}

	bool update()
	{
		QFileInfo info;
		info.setFile(_downloadFileUrl.path());
		QString localExeFileName = Utils::resourcePath(info.fileName());
		QFile::rename(localExeFileName, localExeFileName + ".old");
		return _download(_downloadFileUrl, localExeFileName);
	}

private:
	int _download(QUrl url, const QString& localFileName)
	{
		HttpDownload httpDownload;
		httpDownload.startRequst(url, localFileName);

		QTimer timer;
		timer.setInterval(10000);
		timer.setSingleShot(true);
		bool bErr = false;
		QEventLoop eventLoop;
		connect(&timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit);
		connect(&httpDownload, &HttpDownload::downloadFinished, &eventLoop, &QEventLoop::quit);
		connect(&httpDownload, &HttpDownload::downloadError, &eventLoop, [&]() {
			eventLoop.quit();
			bErr = true;
		});

		timer.start();
		eventLoop.exec();
		if (bErr)
		{
			timer.stop();
			return -1;
		}

		if (timer.isActive())
		{
			timer.stop();
			return 1;
		}
		return 0;
	}

	bool _checkVer()
	{
		QString filePath = Utils::resourcePath(_localVerFilePath);
		QSettings settings(filePath, QSettings::Format::IniFormat);
		settings.setIniCodec(QTextCodec::codecForName("UTF-8"));
		_downloadFileUrl = QUrl(settings.value("/DownLoad/DownLoad").toString());
		bool bRet = _localVer != settings.value("/Ver/ver").toString();
		QFile file(filePath);
		file.remove(); // 删除
		return bRet;
	}

private:
	QString _localVer;         // 本地当前版本
	QString _localVerFilePath; // 下载的文件版本文件路径
	QUrl _downloadFileUrl;     // 需要更新的文件url

signals:
	void updateFinish(bool hasNewVer);
	void updateError(const QString& err);
};
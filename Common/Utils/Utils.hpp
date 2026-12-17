#pragma once
#include <QString>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDir>
#include <QDateTime>

class Utils
{
public:
	static QString applicationDirPath(char* arg = nullptr)
	{
		static QString dir;

		if (arg)
			dir = QFileInfo(QString::fromLocal8Bit(arg)).dir().absolutePath();

		if (QCoreApplication::instance())
			return QCoreApplication::applicationDirPath();

		return dir;
	}

	static QString resourcePath(const QString& resourcePath = "")
	{
		return QDir::cleanPath(applicationDirPath() + '/' + resourcePath);
	}

	static QString dateTime(const QString& format = "yyyy-MM-dd")
	{
		return QDateTime::currentDateTime().toString(format);
	}

	static double timeDiffSec(const QString& startTime, const QString& endTime,
	                          const QString& format = "yyyy-MM-dd hh:mm:ss")
	{
		QDateTime dt1 = QDateTime::fromString(startTime, format);
		QDateTime dt2 = QDateTime::fromString(endTime, format);

		return dt1.secsTo(dt2);
	}
};

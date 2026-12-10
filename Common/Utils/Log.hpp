#pragma once
#include <QString>
#include <QApplication>
#include <QDateTime>
#include <QTextStream>
#include <QFile>
#include <mutex>

class Log
{
public:
	enum class Level
	{		
		ERR,
		INFO
	};

public:
	static void saveLog(const QString& msg, Level level = Level::INFO)
	{
#ifndef LOG_INFO
		if (level == Level::INFO) return;
#endif

#ifndef LOG_ERR
		if (level == Level::ERR) return;
#endif

		QString logFileName = QApplication::applicationDirPath() + "/Log/log.txt";
		QDateTime dateTime = QDateTime::currentDateTime();

		std::lock_guard locker(_mutex);
		QFile file(logFileName);
		if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) return;
		file.write(("[" + dateTime.toString("yyyy-MM-dd hh:mm:ss") + (level == Level::ERR ? " Error" : " INFO") + "]: " + msg + "\r\n").toUtf8());
		file.close();
	}
	static void clearLog(int dayBefore = 7)/*清除 dayBefore 前的记录 但保留Err的记录*/
	{
		QString logFileName = QApplication::applicationDirPath() + "/Log/log.txt";

		std::lock_guard locker(_mutex);
		QFile fileOld(logFileName);
		if (!fileOld.open(QIODevice::ReadOnly)) return;

		QString fileNewPath = logFileName + ".new";
		QFile fileNew(fileNewPath);
		if (!fileNew.open(QIODevice::ReadWrite | QIODevice::Append)) return;

		QTextStream streamOld(&fileOld);
		QTextStream streamNew(&fileNew);
		QString line;
		QString date, level;
		QDateTime dateTime;
		QStringList lst;
		bool logNeedRecord = false;
		while (!streamOld.atEnd())
		{
			line = streamOld.readLine();
			if (logNeedRecord)
			{
				streamNew << line << "\r\n";
				continue;
			}

			lst = line.split("]: ")[0].mid(1).split(" ");
			if (lst.size() < 3) continue;
			
			date = lst.at(0);
			level = lst.at(2);
			dateTime = QDateTime::fromString(date, "yyyy-MM-dd");
			if (dateTime >= QDateTime::currentDateTime().addDays(-dayBefore) && level != "Error")
			{
				logNeedRecord = true;
				streamNew << line << "\r\n";
			}
		}
		fileOld.close();
		fileNew.close();

		fileOld.remove();
		if (!fileNew.rename(logFileName))
		{
			fileNew.remove();
		}
	}

private:
	static inline std::mutex _mutex;
};
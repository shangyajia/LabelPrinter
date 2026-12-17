#pragma once
#include <QString>
#include <QCoreApplication>
#include <QDateTime>
#include <QTextStream>
#include <QTextCodec>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <mutex>

// 未定义时兜底启用日志宏，避免单独编译本头时日志被禁用。
#if !defined(LOG_INFO) && !defined(LOG_ERR)
#define LOG_INFO
#define LOG_ERR
#endif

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
		if (level == Level::INFO)
			return;
#endif
#ifndef LOG_ERR
		if (level == Level::ERR)
			return;
#endif
		const QString logFileName = logDir() + "/log.txt";

		std::lock_guard locker(_mutex);

		// 累计已写字节数，超过阈值才做 stat（避免每条日志都触发文件系统 stat）
		static qint64 writtenBytes = 0;
		writtenBytes += static_cast<qint64>(msg.toUtf8().size()) + 32; // 按 UTF-8 字节估算每行开销
		if (writtenBytes >= kMaxLogBytes)
		{
			writtenBytes = 0;
			// 按大小滚动，避免长期运行的常驻服务把 log.txt 写到无限大
			if (QFileInfo(logFileName).size() > kMaxLogBytes)
			{
				const QString old = logDir() + "/log.1.txt";
				QFile::remove(old);
				QFile::rename(logFileName, old);
			}
		}

		QFile file(logFileName);
		if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
			return;

		const QString line = "[" + QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss") +
		                     (level == Level::ERR ? " Error" : " INFO") + "]: " + msg;

		// 显式 UTF-8（QTextStream 默认 GBK 会改写中文）；Text 模式自动把 \n 转 \r\n，故只写 \n。
		QTextStream ts(&file);
		ts.setCodec("UTF-8");
		ts << line << "\n";
		ts.flush();
		file.close();
	}

	/// 清除保留期(dayBefore)之前的普通记录，Error 记录一律保留。
	static void clearLog(int dayBefore = 7)
	{
		const QString logFileName = logDir() + "/log.txt";

		std::lock_guard locker(_mutex);
		QFile fileOld(logFileName);
		if (!fileOld.open(QIODevice::ReadOnly | QIODevice::Text))
			return;

		const QString fileNewPath = logFileName + ".new";
		QFile::remove(fileNewPath); // 清掉上次中断留下的残留
		QFile fileNew(fileNewPath);
		if (!fileNew.open(QIODevice::WriteOnly | QIODevice::Text))
			return;

		QTextStream streamOld(&fileOld);
		QTextStream streamNew(&fileNew);
		streamOld.setCodec("UTF-8");
		streamNew.setCodec("UTF-8");
		const QDateTime cutoff = QDateTime::currentDateTime().addDays(-dayBefore);

		while (!streamOld.atEnd())
		{
			const QString line = streamOld.readLine();
			const QString head = line.split("]: ").at(0);
			const QStringList lst = head.mid(1).split(" ");
			if (lst.size() < 3)
			{
				// 无法解析的行一律保留，宁可多留也不误删
				streamNew << line << "\n";
				continue;
			}

			// 连时间一起解析，避免只按日期(00:00:00)比较时误删保留期当天的记录
			const QDateTime dt = QDateTime::fromString(lst.at(0) + " " + lst.at(1), "yyyy-MM-dd HH:mm:ss");
			const QString level = lst.at(2);
			if (level == "Error" || !dt.isValid() || dt >= cutoff)
				streamNew << line << "\n";
		}

		fileOld.close();
		fileNew.close();

		// 先备份旧文件再替换，任一步失败都回滚，避免 rename 失败导致日志丢失
		const QString bakPath = logFileName + ".bak";
		QFile::remove(bakPath);
		if (!QFile::rename(logFileName, bakPath))
		{
			QFile::remove(fileNewPath);
			return;
		}
		if (!fileNew.rename(logFileName))
		{
			QFile::rename(bakPath, logFileName);
			QFile::remove(fileNewPath);
			return;
		}
		QFile::remove(bakPath);
	}

private:
	/// 目录只在首次访问时创建，且用函数内静态保证线程安全
	static const QString& logDir()
	{
		static const QString d = []() {
			const QString p = QCoreApplication::applicationDirPath() + "/Log";
			QDir().mkpath(p);
			return p;
		}();
		return d;
	}

	static constexpr qint64 kMaxLogBytes = 5 * 1024 * 1024;
	static inline std::mutex _mutex;
};

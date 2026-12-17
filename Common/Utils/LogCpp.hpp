#pragma once
#include <sstream>
#include <fstream>
#include <mutex>
#include <chrono>

class Log
{
public:
	enum class Level
	{
		ERR,
		INFO
	};

public:
	static void saveLog(const std::string& msg, Level level = Level::INFO)
	{
#ifndef LOG_INFO
		if (level == Level::INFO)
			return;
#endif

#ifndef LOG_ERR
		if (level == Level::ERR)
			return;
#endif

		// QString logFileName = QApplication::applicationDirPath() + "/Log/log.txt";
		// QDateTime dateTime = QDateTime::currentDateTime();
		std::string logFileName = "./Log/log.txt";

		auto now = std::chrono::system_clock::now();
		std::time_t now_time = std::chrono::system_clock::to_time_t(now);
		// 使用localtime转换为tm结构
		std::tm* now_tm = std::localtime(&now_time);
		std::lock_guard locker(_mutex);
		std::stringstream ss;
		ss << std::put_time(now_tm, "%Y-%m-%d %H:%M:%S");
		std::string dateTime = ss.str();

		std::ofstream fstream;
		fstream.open(logFileName, std::ios_base::app);
		if (!fstream.is_open())
			return;
		fstream << "[" << dateTime << (level == Level::ERR ? " Error" : " INFO") << "]: " << msg << "\r\n";
		fstream.close();
	}

private:
	static inline std::mutex _mutex;
};
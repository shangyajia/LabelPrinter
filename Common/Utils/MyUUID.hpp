#pragma once
#include <string>
#include <QString>
#include <QDateTime>
#include <mutex>

class MyUUID
{
public:
	// yyyyMMddhhmmsszzz + 3位自增长数字
	static std::string CreateUUID(const QString& userData = "")
	{
		static std::mutex mtx;
		static int INC = 0;
		std::lock_guard<std::mutex> locker(mtx);
		INC++;
		if (INC > 999)
			INC = 0;
		QString uid = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");
		uid += userData + QString::number(INC).rightJustified(3, '0');
		return uid.toStdString();
	}
};

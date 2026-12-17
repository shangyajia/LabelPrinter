#pragma once
#include <string>
#include <ctime>

#include <QDate>
#include <QString>

namespace Utils
{
/// @brief 将 "yyyy-MM-dd" 格式的日期串按指定格式输出。
///
/// ISn（供应商代码策略）和 ILot（批号策略）都需要做日期格式化，
/// 原先各自手撸 QDate::fromString，收归此处统一。
inline std::string formatDate(const std::string& dateSource, const char* fmt)
{
	return QDate::fromString(QString::fromStdString(dateSource), "yyyy-MM-dd")
	    .toString(QString::fromLatin1(fmt))
	    .toStdString();
}
} // namespace Utils

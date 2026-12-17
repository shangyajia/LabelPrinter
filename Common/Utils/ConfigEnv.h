#pragma once

#include <string>
#include <cstdlib>
#include <algorithm>
#include <cctype>

#pragma execution_character_set("utf-8")

/// @brief 环境变量配置读取工具：LabelServer / Printer 等子工程共用。
///        统一规则：环境变量未设置或为空串时回退默认值；敏感配置禁止写默认密钥。
namespace ConfigEnv
{
inline std::string lowerAscii(std::string v)
{
	std::transform(v.begin(), v.end(), v.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return v;
}

/// @brief 环境变量是否已设置且非空。
inline bool exists(const char* key)
{
	const char* v = std::getenv(key);
	return v != nullptr && *v != '\0';
}

/// @brief 读取环境变量，未设置或为空时回退默认值。
inline std::string getOr(const char* key, const std::string& defVal)
{
	if (const char* v = std::getenv(key); v != nullptr && *v != '\0')
		return std::string(v);
	return defVal;
}

inline bool getBool(const char* key, bool defVal)
{
	const std::string v = lowerAscii(getOr(key, defVal ? "1" : "0"));
	return v == "1" || v == "true" || v == "yes" || v == "on";
}

inline int getInt(const char* key, int defVal, int minVal = 1)
{
	const std::string v = getOr(key, std::to_string(defVal));
	char* end = nullptr;
	const long n = std::strtol(v.c_str(), &end, 10);
	if (end == v.c_str() || n < minVal || n > 1000000)
		return defVal;
	return static_cast<int>(n);
}
} // namespace ConfigEnv

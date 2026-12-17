#pragma once

#include <string>
#include <string_view>

/**** MySql Default **** ↓↓↓ *****************/
#define DEFAULT_DATE "1990-01-01"
#define DEFAULT_DATETIME "1990-01-01 00:00:00"
/**** MySql Default **** ↑↑↑ *****************/

/**** Response Template **** ↓↓↓ *****************/

/// @brief 统一响应结构，字段顺序为 type, message, data。
/// @note message 必须拥有数据：旧实现用 std::string_view 保存构造参数，
///       一旦调用方传入临时 string 就会悬空；改为 std::string 持有副本。
template <typename T> struct ResponseData
{
	ResponseData(int type_, const T& data_, std::string_view msg) : type(type_), message(msg), data(data_) {}
	int type;            // 状态 0 成功 其他失败
	std::string message; // 失败描述
	T data;
	REFLECTION(ResponseData, type, message, data)
};

/**** Response Template **** ↑↑↑ *****************/

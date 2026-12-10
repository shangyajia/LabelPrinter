#pragma once

#include <string>

#include "dbng.hpp"

struct SerialNo
{
	std::string customerCode;
	std::string udePn;
	std::string sn;
	std::string cycleRule;
	std::string cycleKey;
	std::string userId = "SYS";
	std::string updateAt;

};

// 不注册 REGISTER_CONFLICT_KEY：本版本 ormpp 的 get_conflict_keys() 解析 bug
// 会把第二个键解析成空列名，生成 `` 空列名 WHERE（见 Service/SqlUtil.h 顶部说明）。
// serial_no 的更新统一走 SerialNoService::insertSerialNo 的显式 WHERE。

REFLECTION_WITH_NAME(SerialNo, "serial_no",
	customerCode,
	udePn,
	sn,
	cycleRule,
	cycleKey,
	userId,
	updateAt
)
#pragma once

#include <string>

#include "dbng.hpp"

struct SerialNoUpdatePerBatch
{
	std::string customerCode;
	std::string woId;
	std::string pn;
	std::string pkgType;
	std::string sn;
	std::string userId ="SYS";

};

// 不注册 REGISTER_CONFLICT_KEY：本版本 ormpp 的 get_conflict_keys() 解析 bug
// 会把第二个键解析成空列名（见 Service/SqlUtil.h 顶部说明）。
// 更新走 SerialNoUpdatePerBatchService::insertSerialNo 的显式 WHERE，宏是纯地雷。

REFLECTION_WITH_NAME(SerialNoUpdatePerBatch, "sn_update_per_batch",
	customerCode,
	woId,
	pn,
	pkgType,
	sn,
	userId
)
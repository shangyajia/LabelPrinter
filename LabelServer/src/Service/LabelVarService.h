#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/LabelVar.h"

class LabelVarService
{
public:
	/// @brief 使用调用方传入的连接查询（可复用外层事务的连接，省去重复取还）
	template<typename C>
	std::vector<LabelVar> getLabelVar(const C& c, const std::string& custId, const std::string& pkgType)
	{
		std::string sql = "customerCode = ? AND pkgType = ?";
		return c->query_s<LabelVar>(sql, custId, pkgType);
	}
};

class LabelVarServiceFac
{
public:
	LabelVarServiceFac()
	{
		IocContainer::RegisterSimple<LabelVarService>();
	}
};

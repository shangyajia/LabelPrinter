#pragma once

#include <string>
#include <tuple>
#include "../IOC/IOC.hpp"
#include "connection_pool.hpp"
#include "dbng.hpp"
#include "mysql.hpp"

class LotUpdateRuleService
{
public:
	/// @brief 复用调用方的事务连接查询。
	///        原来即使已有事务连接也另开一条连接，单请求会占用 2~4 条池连接；
	///        池满时 get() 阻塞数秒后返回空，被误报成"规则未维护"。
	template <class Conn> std::string getLotUpdateRule(const Conn& conn, const std::string& custId)
	{
		if (!conn)
			return {};

		const auto& ret = conn->query_s<std::tuple<std::string>>(
		    "SELECT updateRule FROM lot_update_rule WHERE customerCode = ? ", custId);

		return ret.empty() ? std::string() : std::get<0>(ret[0]);
	}
};

class LotUpdateRuleServiceFac
{
public:
	LotUpdateRuleServiceFac() { IocContainer::RegisterSimple<LotUpdateRuleService>(); }
};

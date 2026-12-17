#pragma once

#include <string>
#include <tuple>
#include "../IOC/IOC.hpp"
#include "connection_pool.hpp"
#include "dbng.hpp"
#include "mysql.hpp"
#include "Struct/SnBase.h"

class SnBaseService
{
public:
	/// @brief 复用调用方的事务连接查询（避免事务内再开一条池连接，见 SnUpdateRuleService 注释）
	template <class Conn> SnBase getSnBase(const Conn& conn, const std::string& custId)
	{
		if (!conn)
			return SnBase{};

		const auto& ret =
		    conn->query_s<std::tuple<int, int>>("SELECT base, snLength FROM sn_base WHERE customerCode = ? ", custId);

		return ret.empty() ? SnBase{} : SnBase{std::get<0>(ret[0]), std::get<1>(ret[0])};
	}
};

class SnBaseServiceFac
{
public:
	SnBaseServiceFac() { IocContainer::RegisterSimple<SnBaseService>(); }
};
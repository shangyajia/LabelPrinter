#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/OddLotRule.h"

class OddLotRuleService
{
public:
    /// @brief 复用调用方的事务连接查询。
    ///        _printPkgQty 在 genLabel 事务内被调用，若再从池里另取连接，
    ///        池满时 get() 阻塞数秒后返回空，会被误报成"未维护尾数规则"
    ///        （与 SnUpdateRuleService 注释记录的历史问题同源）。
    template<class Conn>
    std::vector<OddLotRule> getOddLotRule(const Conn& conn, const std::string& custId, const std::string& pn)
    {
        if (!conn) return std::vector<OddLotRule>();

        std::string sql = "customerId = ? AND (pn = ? OR pn = ?) ORDER BY (pn = ?) DESC";

        return conn->template query_s<OddLotRule>(sql, custId, pn, "ALL", pn);
    }
};

class OddLotRuleServiceFac
{
public:
	OddLotRuleServiceFac()
	{
		IocContainer::RegisterSimple<OddLotRuleService>();
	}
};

#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/OddLotRule.h"
#include "Const.h"

class OddLotRuleService
{
public:

    template<class Conn>
    std::vector<OddLotRule> getOddLotRule(const Conn& conn, const std::string& custId, const std::string& pn)
    {
        if (!conn) return std::vector<OddLotRule>();

        std::string sql = "customerId = ? AND (pn = ? OR pn = ?) ORDER BY (pn = ?) DESC";

        return conn->template query_s<OddLotRule>(sql, custId, pn, std::string(ALL), pn);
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

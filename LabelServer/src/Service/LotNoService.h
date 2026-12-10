#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/LotNo.h"

class LotNoService
{
public:   

	template<typename C>
	std::vector<LotNo>  getLotNo(const C& c, const std::string& custId, const std::string& udePn,const std::string& cycleRule,const std::string& cycleKey)
	{
		std::string sql = "customerCode = ? AND cycleRule = ? AND cycleKey = ?  AND (udePn = ? OR udePn = ?) ORDER BY (udePn = ?) DESC FOR UPDATE";

		return c->query_s<LotNo>(sql, custId, cycleRule, cycleKey, udePn, "ALL", udePn);
	}

	template<typename C>
	bool lockLotNo(const C& c, const std::string& custId, const std::string& udePn)
	{
		std::string sql = "customerCode = ? AND (udePn = ? OR udePn = ?) FOR UPDATE";

		return !c->query_s<LotNo>(sql, custId, udePn, "ALL").empty();
	}

	template<typename C>
	bool insertLotNo(const C& c, const LotNo& lotNo)
	{

		const std::string where = "customerCode = " + sqlutil::quote(lotNo.customerCode)
			+ " AND udePn = " + sqlutil::quote(lotNo.udePn)
			+ " AND cycleRule = " + sqlutil::quote(lotNo.cycleRule)
			+ " AND cycleKey = " + sqlutil::quote(lotNo.cycleKey);
		if (c->template update_s<&LotNo::lot, &LotNo::userId>(lotNo, where) > 0)
			return true;

		
		return c->insert(lotNo) > 0;
	}
};

class LotNoServiceFac
{
public:
	LotNoServiceFac()
	{
		IocContainer::RegisterSimple<LotNoService>();
	}
};

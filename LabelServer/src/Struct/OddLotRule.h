#pragma once

#include <string>

#include "dbng.hpp"

struct OddLotRule
{
	std::string customerId;
	std::string pn;	
	int lessThanQty = 0; //小于此数量算尾数
	std::string pkgType;
	std::string printPkgType;

	bool operator==(const std::string& pkgType_)const
	{
		return pkgType == pkgType_;
	}
};

REFLECTION_WITH_NAME(OddLotRule, "odd_lot_rule",
	customerId,
	pn,
	lessThanQty,
	pkgType,
	printPkgType
)

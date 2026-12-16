#pragma once

#include <string>

#include "dbng.hpp"

struct LotNo
{
	std::string customerCode;
	std::string udePn;
	std::string pkgType;
	std::string lot;
	std::string cycleRule;
	std::string cycleKey;
	std::string userId = "SYS";
	std::string updateAt;

};

REFLECTION_WITH_NAME(LotNo, "lot_no",
	customerCode,
	udePn,
	pkgType,
	lot,
	cycleRule,
	cycleKey,
	userId,
	updateAt
)
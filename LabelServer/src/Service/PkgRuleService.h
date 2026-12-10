#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/PkgRule.h"

class PkgRuleService
{
public:
    std::vector<PkgRule> getPkgRule(const std::string& custId);
	

};

class PkgRuleServiceFac
{
public:
	PkgRuleServiceFac()
	{
		IocContainer::RegisterSimple<PkgRuleService>();
	}
};

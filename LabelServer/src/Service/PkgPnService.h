#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/PkgPn.h"

class PkgPnService
{
public:
	std::vector<PkgPn> getPkgPn(const std::string& customerId);
};

class PkgPnServiceFac
{
public:
	PkgPnServiceFac()
	{
		IocContainer::RegisterSimple<PkgPnService>();
	}
};

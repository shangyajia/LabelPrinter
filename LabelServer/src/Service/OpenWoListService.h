#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/OpenWoInfo.h"

class OpenWoListService
{
public:
	std::vector<OpenWoInfo> getWoList(const std::string& oriLineId, const std::string& customerPo, std::string& err);

};

class OpenWoListServiceFac
{
public:
	OpenWoListServiceFac()
	{
		IocContainer::RegisterSimple<OpenWoListService>();
	}
};

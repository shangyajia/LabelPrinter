#pragma once

#include "../IOC/IOC.hpp"

class OpenWoPOService
{
public:
	std::vector<std::string> getWoPO(const std::string& oriLineId,std::string& err);

};

class OpenWoPOServiceFac
{
public:
	OpenWoPOServiceFac()
	{
		IocContainer::RegisterSimple<OpenWoPOService>();
	}
};

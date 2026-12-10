#pragma once

#include "../IOC/IOC.hpp"

class CustomerGroupService
{
public:
	std::string getCustomerGroup(const std::string& customerId);
};

class CustomerGroupServiceFac
{
public:
	CustomerGroupServiceFac()
	{
		IocContainer::RegisterSimple<CustomerGroupService>();
	}
};

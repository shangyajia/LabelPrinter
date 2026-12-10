#include "CustomerGroupService.h"


#include "connection_pool.hpp"

#include "mysql.hpp"

#include "dbng.hpp"

using namespace ormpp;

#pragma execution_character_set("utf-8")

CustomerGroupServiceFac customerGroupServiceFac;

std::string CustomerGroupService::getCustomerGroup(const std::string& customerId)
{
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)  return "";
	conn_guard guard(conn);

	std::string sql = "select groupId from label_group where customerId = ?";

	const auto& vec = conn->query_s<std::tuple<std::string>>(sql, customerId);

	if (vec.empty()) return "";
	
	return std::get<0>(vec.front());
}



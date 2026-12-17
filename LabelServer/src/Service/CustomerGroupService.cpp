#include "CustomerGroupService.h"
#include "DbUtil.h"

#pragma execution_character_set("utf-8")

CustomerGroupServiceFac customerGroupServiceFac;

std::string CustomerGroupService::getCustomerGroup(const std::string& customerId)
{
	const auto& vec = fetchOrEmpty<std::tuple<std::string>>([&](std::shared_ptr<dbng<mysql>> conn) {
		return conn->query_s<std::tuple<std::string>>("select groupId from label_group where customerId = ?",
		                                              customerId);
	});

	if (vec.empty())
		return "";
	return std::get<0>(vec.front());
}

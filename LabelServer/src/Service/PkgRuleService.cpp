#include "PkgRuleService.h"
#include "DbUtil.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

PkgRuleServiceFac pkgRuleServiceFac;

std::vector<PkgRule> PkgRuleService::getPkgRule(const std::string& custId)
{
	return fetchOrEmpty<PkgRule>(
		[&](std::shared_ptr<dbng<mysql>> conn) {
			return conn->query_s<PkgRule>(
				"customerCode = ? ORDER BY pkgCate", custId);
		});
}

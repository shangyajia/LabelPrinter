#include "PkgRuleService.h"

#include "../IOC/IOC.hpp"

#include "connection_pool.hpp"

#include "mysql.hpp"

#pragma execution_character_set("utf-8")

using namespace ormpp;

PkgRuleServiceFac pkgRuleServiceFac;


std::vector<PkgRule> PkgRuleService::getPkgRule(const std::string& custId)
{
	
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)  return std::vector<PkgRule>();
	conn_guard guard(conn);

	std::string sql = "customerCode = ? ORDER BY pkgCate";

	return conn->query_s<PkgRule>(sql, custId);
}
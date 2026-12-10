#include "PkgPnService.h"


#include "connection_pool.hpp"

#include "mysql.hpp"

#include "dbng.hpp"

using namespace ormpp;

#pragma execution_character_set("utf-8")

PkgPnServiceFac pkgPnServiceFac;

std::vector<PkgPn> PkgPnService::getPkgPn(const std::string& customerId)
{
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)  return std::vector<PkgPn>();
	conn_guard guard(conn);

	std::string sql = "customerId = ?";

	return conn->query_s<PkgPn>(sql, customerId);
}



#include "PkgPnService.h"
#include "DbUtil.h"

#pragma execution_character_set("utf-8")

PkgPnServiceFac pkgPnServiceFac;

std::vector<PkgPn> PkgPnService::getPkgPn(const std::string& customerId)
{
	return fetchOrEmpty<PkgPn>(
		[&](std::shared_ptr<dbng<mysql>> conn) {
			return conn->query_s<PkgPn>(
				"customerId = ?", customerId);
		});
}

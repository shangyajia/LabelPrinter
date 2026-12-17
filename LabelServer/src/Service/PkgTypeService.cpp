#include "PkgTypeService.h"
#include "DbUtil.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

PkgTypeServiceFac pkgTypeServiceFac;

std::vector<PkgType> PkgTypeService::getPkgType()
{
	return fetchOrEmpty<PkgType>([&](std::shared_ptr<dbng<mysql>> conn) { return conn->query_s<PkgType>(); });
}
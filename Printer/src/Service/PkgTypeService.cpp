#include "PkgTypeService.h"

#pragma execution_character_set("utf-8")

std::vector<PkgType>  PkgTypeService::getPkgType()
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<PkgType>();
	return conn->query_s<PkgType>();
}
#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct PkgType
{
	std::string pkgTypeZH;
	std::string pkgTypeEN;
};

REFLECTION_WITH_NAME(PkgType, "label_package_type",
	pkgTypeZH,
	pkgTypeEN
)
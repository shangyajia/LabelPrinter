#pragma once
#include "dbng.hpp"

struct PkgType
{
	std::string pkgTypeZH;
	std::string pkgTypeEN;
};

REFLECTION_WITH_NAME(PkgType, "label_package_type", pkgTypeZH, pkgTypeEN)
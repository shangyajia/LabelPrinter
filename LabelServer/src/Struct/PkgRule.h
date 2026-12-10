#pragma once

#include <string>

#include "dbng.hpp"

struct PkgRule
{
	int pkgCate = 0;
	std::string pkgType;
	std::string snCmt;
};

REFLECTION_WITH_NAME(PkgRule, "pkg_rule",
	pkgCate,
	pkgType,
	snCmt
)

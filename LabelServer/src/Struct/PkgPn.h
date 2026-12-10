#pragma once

#include <string>

#include "dbng.hpp"

struct PkgPn
{	
	std::string pn;
	std::string pkgType;
	bool operator==(const std::string& pn) const
	{
		return this->pn == pn;
	}
};



REFLECTION_WITH_NAME(PkgPn, "pkg_pn",
	pn,
	pkgType
)
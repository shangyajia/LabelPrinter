#pragma once

#include <string>

#include "dbng.hpp"

struct LabelVar
{	
	std::string customerCode;
	std::string pkgType;
	std::string varType;
};

REFLECTION_WITH_NAME(LabelVar, "label_var",
	customerCode,
	pkgType,
	varType
)
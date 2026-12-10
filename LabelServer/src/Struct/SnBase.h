#pragma once

#include <string>

#include "dbng.hpp"

struct SnBase
{
	int base = 0;
	int snLength = 0;

};

REFLECTION_WITH_NAME(SnBase, "sn_base",
	base,
	snLength

)
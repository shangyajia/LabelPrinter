#pragma once

#include <string>

#include "dbng.hpp"

struct LotBase
{
	int base = 0;
	int lotLength = 0;

};

REFLECTION_WITH_NAME(LotBase, "lot_base",
	base,
	lotLength

)
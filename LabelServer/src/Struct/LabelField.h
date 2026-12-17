#pragma once
#include <string>
#include "dbng.hpp"

struct LabelField
{
	int64_t id = 0;
	std::string fieldZH;
	std::string fieldEN;
};

REFLECTION_WITH_NAME(LabelField, "label_field", id, fieldZH, fieldEN)
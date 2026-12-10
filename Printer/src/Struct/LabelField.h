#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct LabelField
{
	int64_t id = 0;
	std::string fieldZH;
	std::string fieldEN;
};

REFLECTION_WITH_NAME(LabelField, "label_field",
	id,
	fieldZH,
	fieldEN
)
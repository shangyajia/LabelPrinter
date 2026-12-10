#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class ISn
{
public:
	ISn() = default;
	virtual ~ISn() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

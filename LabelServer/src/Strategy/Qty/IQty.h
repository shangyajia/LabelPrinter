#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class IQty
{
public:
	IQty() = default;
	virtual ~IQty() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

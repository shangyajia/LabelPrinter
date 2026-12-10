#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class ILot
{
public:
	ILot() = default;
	virtual ~ILot() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

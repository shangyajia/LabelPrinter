#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class IDateCode
{
public:
	IDateCode() = default;
	virtual ~IDateCode() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

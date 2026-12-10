#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class IUdePn
{
public:
	IUdePn() = default;
	virtual ~IUdePn() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

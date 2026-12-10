#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class ICustomerPo
{
public:
	ICustomerPo() = default;
	virtual ~ICustomerPo() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

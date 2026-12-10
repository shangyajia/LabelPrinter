#pragma once
#include <string>

#include "Struct/GenLabelData.h"

class ICustomerPn
{
public:
	ICustomerPn() = default;
	virtual ~ICustomerPn() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

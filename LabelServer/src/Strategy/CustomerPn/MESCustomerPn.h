#pragma once
#include <string>
#include "ICustomerPn.h"
#include "Struct/GenLabelData.h"

//客户料号来自MES
class MESCustomerPn :public ICustomerPn
{
public:
	MESCustomerPn() = default;
	~MESCustomerPn() = default;

	std::string gen(GenLabelData* pGenData) override;
};

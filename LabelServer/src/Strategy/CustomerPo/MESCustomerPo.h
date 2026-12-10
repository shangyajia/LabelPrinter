#pragma once
#include <string>
#include "ICustomerPo.h"
#include "Struct/GenLabelData.h"

//datecode MES
class MESCustomerPo :public ICustomerPo
{
public:
	MESCustomerPo() = default;
	~MESCustomerPo() = default;

	std::string gen(GenLabelData* pGenData) override;
};

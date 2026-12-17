#pragma once
#include <string>
#include "ICustomerPo.h"

// 客户PO来自MES
class MESCustomerPo : public ICustomerPo
{
public:
	MESCustomerPo() = default;
	~MESCustomerPo() = default;

	std::string gen(GenLabelData* pGenData) override;
};

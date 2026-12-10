#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)(36进制)(固定01)
class SupplierCodeYY3601 :public ISn
{
public:
	SupplierCodeYY3601() = default;
	~SupplierCodeYY3601() = default;

	std::string gen(GenLabelData* pGenData) override;
};

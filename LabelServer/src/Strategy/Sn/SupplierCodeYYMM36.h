#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)(月)(36进制)
class SupplierCodeYYMM36:public ISn
{
public:
	SupplierCodeYYMM36() = default;
	~SupplierCodeYYMM36() = default;

	std::string gen(GenLabelData* pGenData) override;
};

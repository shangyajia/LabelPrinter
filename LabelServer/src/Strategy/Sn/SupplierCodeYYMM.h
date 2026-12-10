#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)(月)
class SupplierCodeYYMM:public ISn
{
public:
	SupplierCodeYYMM() = default;
	~SupplierCodeYYMM() = default;

	std::string gen(GenLabelData* pGenData) override;
};

#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)
class SupplierCodeYY :public ISn
{
public:
	SupplierCodeYY() = default;
	~SupplierCodeYY() = default;

	std::string gen(GenLabelData* pGenData) override;
};

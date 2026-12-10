#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)(月)
class SupplierCodeYYMMDD:public ISn
{
public:
	SupplierCodeYYMMDD() = default;
	~SupplierCodeYYMMDD() = default;

	std::string gen(GenLabelData* pGenData) override;
};

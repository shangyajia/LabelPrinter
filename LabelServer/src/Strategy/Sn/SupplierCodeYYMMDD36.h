#pragma once
#include <string>
#include "ISn.h"
#include "Struct/GenLabelData.h"

//(供應商代碼)(年)(月)(日)(36进制)
class SupplierCodeYYMMDD36 :public ISn
{
public:
	SupplierCodeYYMMDD36() = default;
	~SupplierCodeYYMMDD36() = default;

	std::string gen(GenLabelData* pGenData) override;
};

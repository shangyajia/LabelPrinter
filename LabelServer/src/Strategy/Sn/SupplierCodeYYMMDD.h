#pragma once
#include "SupplierCodeDateBase.h"

//(供應商代碼)(年)(月)(日)
class SupplierCodeYYMMDD : public SupplierCodeDateBase
{
public:
	SupplierCodeYYMMDD() = default;
	~SupplierCodeYYMMDD() = default;

protected:
	const char* dateFmt() const override { return "yyMMdd"; }
};

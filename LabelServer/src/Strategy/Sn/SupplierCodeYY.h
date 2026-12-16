#pragma once
#include "SupplierCodeDateBase.h"

//(供應商代碼)(年)
class SupplierCodeYY : public SupplierCodeDateBase
{
public:
	SupplierCodeYY() = default;
	~SupplierCodeYY() = default;

protected:
	const char* dateFmt() const override { return "yy"; }
};

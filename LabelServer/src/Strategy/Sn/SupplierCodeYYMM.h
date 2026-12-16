#pragma once
#include "SupplierCodeDateBase.h"

//(供應商代碼)(年)(月)
class SupplierCodeYYMM : public SupplierCodeDateBase
{
public:
	SupplierCodeYYMM() = default;
	~SupplierCodeYYMM() = default;

protected:
	const char* dateFmt() const override { return "yyMM"; }
};

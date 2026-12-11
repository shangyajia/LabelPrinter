#pragma once
#include <string>
#include "SnWithSeqBase.h"

//(供應商代碼)(年)(月)(36进制)
class SupplierCodeYYMM36 : public SnWithSeqBase
{
public:
	SupplierCodeYYMM36() = default;
	~SupplierCodeYYMM36() = default;

protected:
	const char* dateFmt() const override { return "yyMM"; }
};

#pragma once
#include <string>
#include "SnWithSeqBase.h"

//(供應商代碼)(年)(36进制)(固定01)
class SupplierCodeYY3601 : public SnWithSeqBase
{
public:
	SupplierCodeYY3601() = default;
	~SupplierCodeYY3601() = default;

protected:
	const char* dateFmt() const override { return "yy"; }
	const char* suffix() const override { return "01"; }
};

#pragma once
#include <string>
#include "SnWithSeqBase.h"

//(供應商代碼)(年)(月)(日)(36进制)
class SupplierCodeYYMMDD36 : public SnWithSeqBase
{
public:
	SupplierCodeYYMMDD36() = default;
	~SupplierCodeYYMMDD36() = default;

protected:
	const char* dateFmt() const override { return "yyMMdd"; }
};

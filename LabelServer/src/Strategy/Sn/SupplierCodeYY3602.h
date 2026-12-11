#pragma once
#include <string>
#include "SnWithSeqBase.h"
#include "Struct/GenLabelData.h"
#include "Sequence/Base36/Base36Calc.h"


/// (供應商代碼)(年)(36进制6码)(36进制2码每次从1开始)
class SupplierCodeYY3602 :public SnWithSeqBase
{
public:
	SupplierCodeYY3602() = default;
	~SupplierCodeYY3602() = default;

	std::string gen(GenLabelData* pGenData) override;

protected:
	const char* dateFmt() const override { return "yy"; }

private:
	Base36Calc base36Cal;
};

#pragma once
#include "ISn.h"
#include "Utils.hpp"

/// @brief 供应商代码 + 生产日期的策略公共骨架（模板方法）。
///
/// SupplierCodeYY / SupplierCodeYYMM / SupplierCodeYYMMDD 仅日期格式串不同：
/// 判空 + ensureSupplier + 拼接供应商代码与日期，子类只提供日期格式。
class SupplierCodeDateBase : public ISn
{
public:
	SupplierCodeDateBase() = default;
	~SupplierCodeDateBase() override = default;

	std::string gen(GenLabelData* pGenData) override
	{
		ensureGenLabelData(pGenData);
		ensureSupplier(pGenData);
		return pGenData->supplierCode + Utils::formatDate(pGenData->prodDate, dateFmt());
	}

protected:
	/// 子类提供日期格式（"yy" / "yyMM" / "yyMMdd"）
	virtual const char* dateFmt() const = 0;
};

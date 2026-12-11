#pragma once
#include <string>

#include "ISn.h"
#include "Utils.hpp"

/// @brief 带流水号递增的供应商代码策略公共骨架（模板方法）。
///
/// 三个子类（YY3601 / YYMM36 / YYMMDD36）前 10 行完全一致：
/// ensureSnGen + ensureSupplier + sequenceInc + 赋值 + isUpdateSn=true，
/// 只有日期格式和可选后缀不同。本类固定走这 5 步，子类只提供日期格式与后缀。
class SnWithSeqBase : public ISn
{
public:
	SnWithSeqBase() = default;
	virtual ~SnWithSeqBase() = default;

	std::string gen(GenLabelData* pGenData) override
	{
		std::string sn = advanceSn(pGenData);
		return pGenData->supplierCode + Utils::formatDate(pGenData->prodDate, dateFmt()) + sn + suffix();
	}

protected:
	/// 前 5 步公共逻辑：ensureSnGen + ensureSupplier + sequenceInc + 赋值 + isUpdateSn=true。
	/// 返回递增后的 sn，供子类在自定义 gen() 中复用。
	std::string advanceSn(GenLabelData* pGenData)
	{
		ensureSnGen(pGenData);
		ensureSupplier(pGenData);

		std::string sn = pGenData->snGenPtr->sequenceInc(pGenData->sn);
		pGenData->sn = sn;
		pGenData->isUpdateSn = true;
		return sn;
	}

	/// 子类提供日期格式（"yy" / "yyMM" / "yyMMdd"）
	virtual const char* dateFmt() const = 0;

	/// 子类提供固定后缀（默认空串；YY3601 返回 "01"）
	virtual const char* suffix() const { return ""; }
};

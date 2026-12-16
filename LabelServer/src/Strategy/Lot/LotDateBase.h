#pragma once
#include "ILot.h"
#include "Utils.hpp"

/// @brief 生产日期批号的策略公共骨架（模板方法）。
///
/// LotYYMMDD / LotYYYYMMDD 仅日期格式串不同：
/// 判空 + 按格式串格式化生产日期，子类只提供日期格式。
class LotDateBase : public ILot
{
public:
	LotDateBase() = default;
	~LotDateBase() override = default;

	std::string gen(GenLabelData* pGenData) override
	{
		ensureGenLabelData(pGenData);
		return Utils::formatDate(pGenData->prodDate, dateFmt());
	}

protected:
	/// 子类提供日期格式（"yyMMdd" / "yyyyMMdd"）
	virtual const char* dateFmt() const = 0;
};

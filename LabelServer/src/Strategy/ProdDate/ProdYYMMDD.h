#pragma once
#include <string>
#include "IProdDate.h"

/// 生产日期策略：yyMMdd 格式
class ProdYYMMDD : public IProdDate
{
public:
	ProdYYMMDD() = default;
	~ProdYYMMDD() = default;

	std::string gen(GenLabelData* pGenData) override;
};

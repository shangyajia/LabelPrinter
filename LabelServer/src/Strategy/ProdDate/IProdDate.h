#pragma once
#include <string>

#include "Struct/GenLabelData.h"

/// 生产日期策略接口
class IProdDate
{
public:
	IProdDate() = default;
	virtual ~IProdDate() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;
};

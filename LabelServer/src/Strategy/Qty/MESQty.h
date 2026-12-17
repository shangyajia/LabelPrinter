#pragma once
#include <string>
#include "IQty.h"

// 数量来自MES
class MESQty : public IQty
{
public:
	MESQty() = default;
	~MESQty() = default;

	std::string gen(GenLabelData* pGenData) override;
};

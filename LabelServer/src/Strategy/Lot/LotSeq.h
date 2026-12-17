#pragma once
#include <string>
#include "ILot.h"

// 带进制批号
class LotSeq : public ILot
{
public:
	LotSeq() = default;
	~LotSeq() = default;

	std::string gen(GenLabelData* pGenData) override;
};

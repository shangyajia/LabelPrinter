#pragma once
#include <string>
#include "ILot.h"

// 最小包装批号带进制接续
class LotSeqMini : public ILot
{
public:
	LotSeqMini() = default;
	~LotSeqMini() = default;

	std::string gen(GenLabelData* pGenData) override;
};

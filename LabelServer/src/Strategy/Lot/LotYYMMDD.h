#pragma once
#include <string>
#include "ILot.h"

//2位年 2位月 2位天
class LotYYMMDD :public ILot
{
public:
	LotYYMMDD() = default;
	~LotYYMMDD() = default;

	std::string gen(GenLabelData* pGenData) override;
};

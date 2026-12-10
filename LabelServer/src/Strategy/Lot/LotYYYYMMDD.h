#pragma once
#include <string>
#include "ILot.h"

//4位年 2位月 2位天
class LotYYYYMMDD :public ILot
{
public:
	LotYYYYMMDD() = default;
	~LotYYYYMMDD() = default;

	std::string gen(GenLabelData* pGenData) override;
};

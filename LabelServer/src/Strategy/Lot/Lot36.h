#pragma once
#include <string>
#include "ILot.h"

//Lot是36进制流水号
class Lot36 :public ILot
{
public:
	Lot36() = default;
	~Lot36() = default;

	std::string gen(GenLabelData* pGenData) override;
};

#pragma once
#include <string>
#include "IUdePn.h"
#include "Struct/GenLabelData.h"

//数量来自MES
class MESUdePn :public IUdePn
{
public:
	MESUdePn() = default;
	~MESUdePn() = default;

	std::string gen(GenLabelData* pGenData) override;
};

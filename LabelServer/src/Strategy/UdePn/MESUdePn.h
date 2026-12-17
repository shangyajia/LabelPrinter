#pragma once
#include <string>
#include "IUdePn.h"

// UDE料号来自MES
class MESUdePn : public IUdePn
{
public:
	MESUdePn() = default;
	~MESUdePn() = default;

	std::string gen(GenLabelData* pGenData) override;
};

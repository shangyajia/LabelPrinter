#pragma once
#include <string>
#include "IUdePn.h"

//自定义input 为空返回udePn,否则返回inputPn
class UdePn :public IUdePn
{
public:
	UdePn() = default;
	~UdePn() = default;

	std::string gen(GenLabelData* pGenData) override;
};

#pragma once
#include "../IBaseCalc.h"

class Base10Calc :public IBaseCalc
{
public:
	Base10Calc() = default;
	~Base10Calc() = default;

	//序列号累加	
	std::string sequenceInc(const std::string& startSeq) override;

};

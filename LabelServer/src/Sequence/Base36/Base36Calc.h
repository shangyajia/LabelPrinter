#pragma once
#include "../IBaseCalc.h"

class Base36Calc :public IBaseCalc
{
public:
	Base36Calc() = default;
	~Base36Calc() = default;

	//序列号累加	
	std::string sequenceInc(const std::string& startSeq) override;

};

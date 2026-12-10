#pragma once
#include <string>


// 不同进制计算接口
class IBaseCalc
{
public:
	IBaseCalc() = default;
	virtual ~IBaseCalc() = default;

	//+1
	virtual std::string sequenceInc(const std::string& startSeq)  = 0;
};

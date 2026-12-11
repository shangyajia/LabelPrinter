#pragma once
#include "../IBaseCalc.h"
#include "../CommonBaseCalc.h"

/// 10 进制序列递增（字符表注入）
class Base10Calc : public CommonBaseCalc
{
public:
	Base10Calc()
		: CommonBaseCalc("0123456789")
	{
	}
};

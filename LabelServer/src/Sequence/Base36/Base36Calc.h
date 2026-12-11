#pragma once
#include "../IBaseCalc.h"
#include "../CommonBaseCalc.h"

/// 36 进制序列递增（字符表注入：0-9 + A-Z）
class Base36Calc : public CommonBaseCalc
{
public:
	Base36Calc()
		: CommonBaseCalc("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ")
	{
	}
};

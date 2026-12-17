#pragma once
#include "LotDateBase.h"

// 2位年 2位月 2位天
class LotYYMMDD : public LotDateBase
{
public:
	LotYYMMDD() = default;
	~LotYYMMDD() = default;

protected:
	const char* dateFmt() const override { return "yyMMdd"; }
};

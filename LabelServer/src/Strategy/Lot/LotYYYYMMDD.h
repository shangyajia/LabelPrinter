#pragma once
#include "LotDateBase.h"

// 4位年 2位月 2位天
class LotYYYYMMDD : public LotDateBase
{
public:
	LotYYYYMMDD() = default;
	~LotYYYYMMDD() = default;

protected:
	const char* dateFmt() const override { return "yyyyMMdd"; }
};

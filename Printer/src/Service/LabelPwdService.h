#pragma once
#include "ServiceHeader.h"

#include "Struct/LabelPwd.h"

class LabelPwdService
{
public:
	LabelPwd getUserPermission(const std::string& userId, const std::string& pwd);
};

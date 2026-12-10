#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct LabelPwd
{
	std::string userId;
	std::string userName;
	int permission = -1;
};

REFLECTION_WITH_NAME(LabelPwd, "label_pwd",
	userId,
	userName,
	permission
)

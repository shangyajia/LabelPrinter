#pragma once
#include <string>
#include "dbng.hpp"

struct LabelPwd
{
	std::string userId;
	std::string userName;
	int permission = -1;
};

REFLECTION_WITH_NAME(LabelPwd, "label_pwd", userId, userName, permission)

#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/LabelPwd.h"

class LabelPwdService
{
public:
	std::vector<LabelPwd> getUserPwd(const std::string& userId, const std::string& pwd);
};

class LabelPwdServiceFac
{
public:
	LabelPwdServiceFac() { IocContainer::RegisterSimple<LabelPwdService>(); }
};

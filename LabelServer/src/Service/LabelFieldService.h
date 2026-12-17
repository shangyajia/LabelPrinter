#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/LabelField.h"

class LabelFieldService
{
public:
	std::vector<LabelField> getLabelField();
};

class LabelFieldServiceFac
{
public:
	LabelFieldServiceFac() { IocContainer::RegisterSimple<LabelFieldService>(); }
};

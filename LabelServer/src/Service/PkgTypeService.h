#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/PkgType.h"

class PkgTypeService
{
public:
	std::vector<PkgType> getPkgType();
};

class PkgTypeServiceFac
{
public:
	PkgTypeServiceFac() { IocContainer::RegisterSimple<PkgTypeService>(); }
};

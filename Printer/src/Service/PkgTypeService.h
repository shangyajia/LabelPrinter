#pragma once
#include "ServiceHeader.h"

#include "Struct/PkgType.h"

class PkgTypeService
{
public:
	std::vector<PkgType> getPkgType();
};

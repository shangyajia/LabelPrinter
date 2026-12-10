#pragma once
#include <string>
#include "IDateCode.h"
#include "Struct/GenLabelData.h"

//datecode MES
class MESDateCode :public IDateCode
{
public:
	MESDateCode() = default;
	~MESDateCode() = default;

	std::string gen(GenLabelData* pGenData) override;
};

#include "LotYYYYMMDD.h"

#include "Utils.hpp"
#include <stdexcept>


std::string LotYYYYMMDD::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
	return Utils::formatDate(pGenData->prodDate, "yyyyMMdd");
}

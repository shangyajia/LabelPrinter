#include "LotYYMMDD.h"

#include "Utils.hpp"
#include <stdexcept>


std::string LotYYMMDD::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
	return Utils::formatDate(pGenData->prodDate, "yyMMdd");
}

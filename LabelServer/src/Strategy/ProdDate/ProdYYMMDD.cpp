#include "ProdYYMMDD.h"
#include <stdexcept>

#include "Utils.hpp"

#pragma execution_character_set("utf-8")

std::string ProdYYMMDD::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	if (pGenData->prodDate.empty())
		return "";

	return Utils::formatDate(pGenData->prodDate, "yyMMdd");
}
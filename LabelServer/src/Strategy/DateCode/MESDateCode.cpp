#include "MESDateCode.h"
#include <stdexcept>

std::string MESDateCode::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
	if (pGenData->DateCode.empty()) return "";

	return pGenData->DateCode.substr(0, 4);
}
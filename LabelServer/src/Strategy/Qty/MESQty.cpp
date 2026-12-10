#include "MESQty.h"
#include <stdexcept>


std::string MESQty::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
	return std::to_string(pGenData->packageQty);
}
#include "MESUdePn.h"
#include <stdexcept>

std::string MESUdePn::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
	return pGenData->UdePn;
}
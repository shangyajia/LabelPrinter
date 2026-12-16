#include "UdePn.h"
#include <stdexcept>

#pragma execution_character_set("utf-8")

std::string UdePn::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	
	if (!pGenData->inputPn.empty())
		return pGenData->inputPn;

	return pGenData->UdePn;
}
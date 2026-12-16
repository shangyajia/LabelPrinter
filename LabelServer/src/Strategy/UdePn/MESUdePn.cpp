#include "MESUdePn.h"
#include <stdexcept>

std::string MESUdePn::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	

	return pGenData->UdePn;
}
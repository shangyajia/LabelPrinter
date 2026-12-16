#include "MESQty.h"
#include <stdexcept>


std::string MESQty::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	return std::to_string(pGenData->packageQty);
}
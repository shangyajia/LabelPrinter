#include "MESCustomerPo.h"
#include <stdexcept>

std::string MESCustomerPo::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	return pGenData->CustomerPo;
}
#include "MESCustomerPn.h"
#include <stdexcept>



std::string MESCustomerPn::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);


	return pGenData->CustomerPn;
}
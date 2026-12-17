#include "MESDateCode.h"
#include <stdexcept>

std::string MESDateCode::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	if (pGenData->DateCode.empty())
		return "";

	return pGenData->DateCode.substr(0, 4);
}
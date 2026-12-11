#include "SupplierCodeYY.h"

#include "Utils.hpp"
#include <stdexcept>


std::string SupplierCodeYY::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	ensureSupplier(pGenData);

	return pGenData->supplierCode + Utils::formatDate(pGenData->prodDate, "yy");
}
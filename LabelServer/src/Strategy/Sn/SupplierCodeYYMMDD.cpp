#include "SupplierCodeYYMMDD.h"
#include "Utils.hpp"
#include <stdexcept>


std::string SupplierCodeYYMMDD::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	ensureSupplier(pGenData);

	return pGenData->supplierCode + Utils::formatDate(pGenData->prodDate, "yyMMdd");
}
#include "SupplierCodeYY.h"

#include "Service/SupplierCodeService.h"
#include "IOC/IOC.hpp"
#include <QDate>
#include <stdexcept>


std::string SupplierCodeYY::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	if (pGenData->supplierCode.empty())
	{
		auto srv = IocContainer::Obj<SupplierCodeService>();
		pGenData->supplierCode = srv->getSupplierCodeOrThrow(pGenData->conn, pGenData->CustomerId);
	}

	
	QString date = QDate::fromString(QString::fromStdString(pGenData->prodDate), "yyyy-MM-dd").toString("yy");
	return pGenData->supplierCode + date.toStdString();
}
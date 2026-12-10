#include "SupplierCodeYYMMDD.h"

#include "Service/SupplierCodeService.h"
#include "IOC/IOC.hpp"
#include <QDate>
#include <stdexcept>


std::string SupplierCodeYYMMDD::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	if (pGenData->supplierCode.empty())
	{
		auto srv = IocContainer::Obj<SupplierCodeService>();
		pGenData->supplierCode = srv->getSupplierCodeOrThrow(pGenData->conn, pGenData->CustomerId);
	}

	//2764246301(供應商代碼不變)+24(2024年)+06(月份)
	//QString date = QDate::currentDate().toString("yyMM");
	QString date = QDate::fromString(QString::fromStdString(pGenData->prodDate), "yyyy-MM-dd").toString("yyMMdd");
	return pGenData->supplierCode + date.toStdString();
}
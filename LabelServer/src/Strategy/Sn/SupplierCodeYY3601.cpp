#include "SupplierCodeYY3601.h"
#include <stdexcept>

#include "Service/SupplierCodeService.h"
#include "IOC/IOC.hpp"
#include <QDate>


std::string SupplierCodeYY3601::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData || nullptr == pGenData->snGenPtr)
	{
		// 标签变量里没有配置 Sn 时 snGenPtr 为空，裸解引用会直接崩进程
		throw std::runtime_error("流水号生成器未初始化（检查 label_var 是否配置了 Sn）");
	}

	if (pGenData->supplierCode.empty())
	{
		auto srv = IocContainer::Obj<SupplierCodeService>();
		pGenData->supplierCode = srv->getSupplierCodeOrThrow(pGenData->conn, pGenData->CustomerId);
	}

	std::string sn = pGenData->snGenPtr->sequenceInc(pGenData->sn);

	pGenData->sn = sn;

	pGenData->isUpdateSn = true;

	//QString date = QDate::currentDate().toString("yyMM");
	QString date = QDate::fromString(QString::fromStdString(pGenData->prodDate), "yyyy-MM-dd").toString("yy");

	return pGenData->supplierCode + date.toStdString() + sn + "01";
}
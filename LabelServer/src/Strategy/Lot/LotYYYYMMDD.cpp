#include "LotYYYYMMDD.h"

#include <QDate>
#include <stdexcept>


std::string LotYYYYMMDD::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
//	QString date = QDate::currentDate().toString("yyyyMMdd");
	QString date = QDate::fromString(QString::fromStdString(pGenData->prodDate), "yyyy-MM-dd").toString("yyyyMMdd");
	return date.toStdString();
}
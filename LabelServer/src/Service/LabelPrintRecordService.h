#pragma once
#include <vector>
#include "../IOC/IOC.hpp"
#include "Struct/LabelPrintRecord.h"

class LabelPrintRecordService
{
public:
	bool insPrintRecord(const LabelPrintRecord& trx);
	std::vector<LabelPrintRecord_t> getPrintRecord(const std::string& woId);
	std::vector<LabelPrintRecord_t> getPrintRecordByTrxGuid(const std::string& trxGuid);
	std::vector<LabelPrintRecord_t> getPrintRecordId(int id);
};

class LabelPrintRecordServiceFac
{
public:
	LabelPrintRecordServiceFac() { IocContainer::RegisterSimple<LabelPrintRecordService>(); }
};

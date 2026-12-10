#pragma once
#include "ServiceHeader.h"

#include "Struct/LabelPrintRecord.h"

class LabelPrintRecordService
{
public:
	bool insPrintRecord(const LabelPrintRecord& trx);
	std::vector<LabelPrintRecord_t> getPrintRecord(const std::string& woId);
	std::vector<LabelPrintRecord_t> getPrintRecordByTrxGuid(const std::string& trxGuid);
	LabelPrintRecord_t getPrintRecordId(int id);
};

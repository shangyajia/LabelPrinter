#pragma once
#include <vector>
#include "Struct/LabelPrintRecord.h"

class LabelPrintRecordService
{
public:
	bool insPrintRecord(const LabelPrintRecord& record);
	std::vector<LabelPrintRecord_t> getPrintRecord(const QString& woId);
	std::vector<LabelPrintRecord_t> getPrintRecordByTrxGuid(const QString& trxGuid);
	LabelPrintRecord_t getPrintRecordId(int id);

private:
	std::vector<LabelPrintRecord_t> _fillRecord(const QByteArray& byteArr, QString& err);
};

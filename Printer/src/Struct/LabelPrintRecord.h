#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct LabelPrintRecord
{
	std::string lineId;
	std::string woID;
	std::string customerCode;
	std::string pol;
	std::string labelType;
	std::string label;
	std::string trxGuid;
};

REFLECTION_WITH_NAME(LabelPrintRecord, "label_print_record",
	lineId,
	woID,
	customerCode,
	pol,
	labelType,
	label,
	trxGuid
)

struct LabelPrintRecord_t :public LabelPrintRecord
{
	int64_t id = 0;
	std::string recordTime;
};

REFLECTION_WITH_NAME(LabelPrintRecord_t, "label_print_record",
	id,
	recordTime,
	lineId,
	woID,
	customerCode,
	pol,
	labelType,
	label,
	trxGuid
)
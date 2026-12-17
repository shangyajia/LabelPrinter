#pragma once
#include <QString>

struct LabelPrintRecord
{
	QString lineId;
	QString woID;
	QString customerCode;
	QString pol;
	QString labelType;
	QString label;
	QString trxGuid;
};

struct LabelPrintRecord_t : public LabelPrintRecord
{
	int64_t id = 0;
	QString recordTime;
};

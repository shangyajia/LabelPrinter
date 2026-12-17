#pragma once

#include "IRemotePrint.h"

// DG 高速线（Edge-core 鈺登）客户
class EdgecorePrint : public IRemotePrint
{

public:
	EdgecorePrint(PrinterPrivate* pp);

	void print() override;

private:
	QString _printRemote(const QString& udePn, const QString& startSN, int cnt);
};

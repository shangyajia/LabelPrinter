#pragma once

#include "IRemotePrint.h"

#include "Service/HttpService.h"

class MESPrint:public IRemotePrint
{
	
public:
	MESPrint(PrinterPrivate* pp);

	void print()  override;
	bool print(const QString& pkgTypeZH, const QString& woId, int batchQty, const QString& prodDate, const QString& inputPn)override;

private:
	QString _printRemote(const QString& custID, const QString& pol, const QString& pkgTypeZH, const QString& woId, int batchQty, const QString& prodDate,const QString& inputPn="");
	QString _printCreate(const QString& WoId, const QString& PackageType, int batchQty, const QString& prodDate, const QString& inputPn = "");
	QString _printByWsRx(const QString& WoId, const QString& PackageType,const QString& rxJson);
	void _savePrintContent(const QString& fileName, QStringList& header);

private:
	HttpService _httpSrv;
};

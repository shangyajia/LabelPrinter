#pragma once
#include "../../PrinterPrivate.h"


class PrinterPrivate;

class IRemotePrint
{
public:
	IRemotePrint() = default;
	IRemotePrint(PrinterPrivate* pp)
		:_printerPrv(pp)
	{
	}

	virtual void print() = 0;
	virtual bool print(const QString& pkgTypeZH, const QString& woId,int batchQty, const QString& prodDate, const QString& inputPn) { return false; }

protected:
	PrinterPrivate* _printerPrv = nullptr;
};


class RemotePrintFac
{
public:
	static std::unique_ptr<IRemotePrint> CreateRemotePrint(PrinterPrivate* pp, QString cate = "MES");
};
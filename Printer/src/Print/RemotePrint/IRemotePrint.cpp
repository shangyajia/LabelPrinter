#include "IRemotePrint.h"

#include "MESPrint.h"
#include "EdgecorePrint.h"

std::unique_ptr<IRemotePrint> RemotePrintFac::CreateRemotePrint(PrinterPrivate* pp, QString cate)
{
	if ("MES" == cate)
	{
		return std::make_unique<MESPrint>(pp);
	}
	else if ("EDGE_CORE" == cate)
	{
		return std::make_unique<EdgecorePrint>(pp);
	}

	return nullptr;
}
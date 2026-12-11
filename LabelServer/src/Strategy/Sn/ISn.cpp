#include "ISn.h"

#include "Sequence/SnGen/SnGen.h"
#include "Service/SupplierCodeService.h"
#include "IOC/IOC.hpp"

void ISn::ensureSnGen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	if (nullptr != pGenData->snGenPtr)
		return;

	pGenData->snGenPtr = std::make_unique<SnGen>();
	if (!pGenData->snGenPtr->init(pGenData->conn, pGenData->custCode(),
	                              pGenData->UdePn, pGenData->prodDate, pGenData->snRule))
		throw std::runtime_error(pGenData->snGenPtr->getLastErr());
	pGenData->sn = pGenData->snGenPtr->getSequence();
}

void ISn::ensureSupplier(GenLabelData* pGenData)
{
	if (pGenData->supplierCode.empty())
	{
		auto srv = IocContainer::Obj<SupplierCodeService>();
		pGenData->supplierCode = srv->getSupplierCodeOrThrow(pGenData->conn, pGenData->CustomerId);
	}
}

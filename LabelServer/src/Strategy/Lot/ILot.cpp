#include "ILot.h"

#include "Sequence/LotGen/LotGen.h"

void ILot::ensureLotGen(GenLabelData* pGenData, const std::string& seqInitRule)
{
	if (nullptr != pGenData->lotGenPtr)
		return;

	pGenData->lotGenPtr = std::make_unique<LotGen>();
	pGenData->lotRule = seqInitRule;
	if (!pGenData->lotGenPtr->init(pGenData->conn, pGenData->custCode(), pGenData->packageType.pkgType, pGenData->UdePn,
	                               pGenData->prodDate, seqInitRule))
		throw std::runtime_error(pGenData->lotGenPtr->getLastErr());
	pGenData->lot = pGenData->lotGenPtr->getSequence();
}

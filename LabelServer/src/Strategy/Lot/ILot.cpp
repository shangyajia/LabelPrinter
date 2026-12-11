#include "ILot.h"

#include "Sequence/LotGen/LotGen.h"

void ILot::ensureLotGen(GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");

	if (nullptr != pGenData->lotGenPtr)
		return;

	pGenData->lotGenPtr = std::make_unique<LotGen>();
	if (!pGenData->lotGenPtr->init(pGenData->conn, pGenData->custCode(),
	                              pGenData->UdePn, pGenData->prodDate, ""))
		throw std::runtime_error(pGenData->lotGenPtr->getLastErr());
	pGenData->lot = pGenData->lotGenPtr->getSequence();
}

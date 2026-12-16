#include "LotSeq.h"

#pragma execution_character_set("utf-8")

std::string LotSeq::gen(GenLabelData* pGenData)
{
	ensureLotGen(pGenData);
	pGenData->lot = pGenData->lotGenPtr->sequenceInc(pGenData->lot);
	pGenData->isUpdateLot = true;

	return pGenData->lot;
}

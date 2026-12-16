#include "LotSeqMini.h"
#include <stdexcept>
#include "Const.h"

#pragma execution_character_set("utf-8")

std::string LotSeqMini::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);

	ensureLotGen(pGenData, pGenData->isMiniPkg ? "" : SEQ_INIT_SELF);
	pGenData->lot = pGenData->lotGenPtr->sequenceInc(pGenData->lot);
	pGenData->isUpdateLot = true;

	return pGenData->lot;
}

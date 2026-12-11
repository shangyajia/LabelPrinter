#include "Lot36.h"

std::string Lot36::gen(GenLabelData* pGenData)
{
	ensureLotGen(pGenData);

	// 每张标签递增一次（sequenceInc 内部会校验 36 进制合法性并防止溢出）
	pGenData->lot = pGenData->lotGenPtr->sequenceInc(pGenData->lot);
	pGenData->isUpdateLot = true;

	return pGenData->lot;
}

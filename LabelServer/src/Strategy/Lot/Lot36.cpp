#include "Lot36.h"
#include <stdexcept>
#include <memory>
#include "Sequence/LotGen/LotGen.h"

std::string Lot36::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData || nullptr == pGenData->conn)
	{
		throw std::runtime_error("批号生成器未初始化（缺少 GenLabelData 或事务连接）");
	}

	// 懒初始化：只有真正配置了 36 进制流水批号的客户才会走到本策略。
	// 用日期批号(LotYYMMDD/LotYYYYMMDD)的客户不进这里，无需维护 lot 相关表。
	// 与流水号 SN 对称：起始批号取一次，之后每张标签递增，末尾统一写回。
	if (nullptr == pGenData->lotGenPtr)
	{
		pGenData->lotGenPtr = std::make_unique<LotGen>();
		if (!pGenData->lotGenPtr->init(
			pGenData->conn, pGenData->custCode(), pGenData->UdePn, pGenData->prodDate, ""))
		{
			std::string err = pGenData->lotGenPtr->getLastErr();
			pGenData->lotGenPtr.reset();
			throw std::runtime_error(err);
		}
		pGenData->lot = pGenData->lotGenPtr->getSequence();
	}

	// 每张标签递增一次（sequenceInc 内部会校验 36 进制合法性并防止溢出）
	pGenData->lot = pGenData->lotGenPtr->sequenceInc(pGenData->lot);
	pGenData->isUpdateLot = true;

	return pGenData->lot;
}

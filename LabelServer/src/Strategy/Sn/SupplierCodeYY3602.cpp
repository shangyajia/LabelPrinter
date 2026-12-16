#include "SupplierCodeYY3602.h"

#include <stdexcept>

#include "Utils.hpp"
#include "Service/SerialNoUpdatePerBatchService.h"

std::string SupplierCodeYY3602::gen(GenLabelData* pGenData)
{
	// 前 5 步复用 SnWithSeqBase::advanceSn（ensureSnGen + ensureSupplier + sequenceInc + 赋值 + isUpdateSn=true）
	std::string sn = advanceSn(pGenData);

	// 批次后缀：整批只读一次并缓存，之后逐张内存递增，末张写回一次
	if (!pGenData->batchSuffixLoaded)
	{
		//最小包装从 0 开始
		if (pGenData->isMiniPkg)
		{
			pGenData->batchSuffix = "00";
		}
		else
		{
			auto snSrv = IocContainer::Obj<SerialNoUpdatePerBatchService>();
			const auto vec = snSrv->getSerialNo(pGenData->conn, pGenData->custCode(), pGenData->WoId);
			pGenData->batchSuffix = vec.empty() ? "00" : vec[0].sn;
		}

		pGenData->batchSuffixLoaded = true;
	}

	const std::string suffixSn = base36Cal.sequenceInc(pGenData->batchSuffix);
	pGenData->batchSuffix = suffixSn;

	std::string ret = pGenData->supplierCode + Utils::formatDate(pGenData->prodDate, "yy") + sn + suffixSn;

	// 仅末张写回一次：最后一批最后一张归零（下一工单从 01 重新开始），否则写递增后的值。
	// 整批同事务内中间写不可见、崩溃整体回滚，只有最终值有意义，故无需每张落库。
	if (pGenData->isLastOne)
	{
		std::string custCode = pGenData->custCode();
		SerialNoUpdatePerBatch batchSn;
		batchSn.customerCode = custCode;
		batchSn.woId = pGenData->WoId;
		batchSn.pn = pGenData->UdePn;
		batchSn.pkgType = pGenData->packageType.pkgType;
		batchSn.sn = pGenData->isLastBatch ? "00" : suffixSn;

		auto snSrv = IocContainer::Obj<SerialNoUpdatePerBatchService>();
		// 写失败抛异常让 TxGuard 回滚：末张后缀没落库就继续，下一批会从旧序号重打导致重复。
		if (!snSrv->insertSerialNo(pGenData->conn, batchSn))
		{
			throw std::runtime_error("写入批次流水号失败: "
				+ custCode + "," + pGenData->WoId);
		}
	}

	return ret;
}

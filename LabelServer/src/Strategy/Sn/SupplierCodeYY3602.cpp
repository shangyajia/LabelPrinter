#include "SupplierCodeYY3602.h"

#include "Service/SupplierCodeService.h"
#include "Service/SerialNoUpdatePerBatchService.h"
#include "IOC/IOC.hpp"
#include <QDate>
#include <stdexcept>

std::string SupplierCodeYY3602::gen(GenLabelData* pGenData)
{
	if (nullptr == pGenData || nullptr == pGenData->snGenPtr)
	{
		// 标签变量里没有配置 Sn 时 snGenPtr 为空，裸解引用会直接崩进程
		throw std::runtime_error("流水号生成器未初始化（检查 label_var 是否配置了 Sn）");
	}

	if (pGenData->supplierCode.empty())
	{
		auto srv = IocContainer::Obj<SupplierCodeService>();
		pGenData->supplierCode = srv->getSupplierCodeOrThrow(pGenData->conn, pGenData->CustomerId);
	}

	std::string sn = pGenData->snGenPtr->sequenceInc(pGenData->sn);

	pGenData->sn = sn;

	pGenData->isUpdateSn = true;
	
	QString date = QDate::fromString(QString::fromStdString(pGenData->prodDate), "yyyy-MM-dd").toString("yy");

	// 批次后缀：整批只读一次并缓存，之后逐张内存递增，末张写回一次
	if (!pGenData->batchSuffixLoaded)
	{
		auto snSrv = IocContainer::Obj<SerialNoUpdatePerBatchService>();		

		const auto& vec = snSrv->getSerialNo(pGenData->conn, pGenData->custCode(), pGenData->UdePn);
		pGenData->batchSuffix = vec.empty() ? "00" : vec[0].sn;
		pGenData->batchSuffixLoaded = true;
	}

	const std::string suffixSn = base36Cal.sequenceInc(pGenData->batchSuffix);
	pGenData->batchSuffix = suffixSn;

	std::string ret = pGenData->supplierCode + date.toStdString() + sn + suffixSn;

	// 仅末张写回一次：最后一批最后一张归零（下一工单从 01 重新开始），否则写递增后的值。
	// 整批同事务内中间写不可见、崩溃整体回滚，只有最终值有意义，故无需每张落库。
	if (pGenData->isLastOne)
	{
		std::string custCode = pGenData->custCode();
		SerialNoUpdatePerBatch batchSn;
		batchSn.customerCode = custCode;
		batchSn.udePn = pGenData->UdePn;
		batchSn.sn = pGenData->isLastBatch ? "00" : suffixSn;

		auto snSrv = IocContainer::Obj<SerialNoUpdatePerBatchService>();
		// 写失败抛异常让 TxGuard 回滚：末张后缀没落库就继续，下一批会从旧序号重打导致重复。
		if (!snSrv->insertSerialNo(pGenData->conn, batchSn))
		{
			throw std::runtime_error("写入批次流水号失败: "
				+ custCode + "," + pGenData->UdePn);
		}
	}

	return ret;
}
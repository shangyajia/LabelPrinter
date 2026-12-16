#pragma once

#include <stdexcept>

#include "MESWoInfo.h"
#include "Sequence/ISequence.h"


//生成标签传输数据
struct GenLabelData :public MESWoInfo
{
	GenLabelData() = default;
	GenLabelData(const MESWoInfo& mesWoInfo)
		:MESWoInfo(mesWoInfo)
	{
	}
	PackageType packageType;	//包装类型
	int batchQty = 0;			//打印数量
	int packageQty = 0;			//包装数量	
	std::string sn;				//流水号	
	std::string lot;			//批号（Lot36 策略逐张递增用）

	std::string prodDate;		//生产日期
	std::string inputPn;		//自定义pn

	bool isUpdateSn = false;	//流水号是否需要更新
	bool isUpdateLot = false;	//批号是否需要写回
	bool isLastBatch = false;	//是否是最后一批,nextPkgType为空
	bool isLastOne = false;		//是否数量为最后一个
	bool isMiniPkg = false;     //是否为最小包装

	std::string supplierCode;   //供应商代码

	std::string snRule;			//流水号规则,SELF:每次从1开始
	std::string lotRule;

	std::string batchSuffix;        // 批次后缀缓存（YY3602 批内逐张递增，仅末张落库）
	bool batchSuffixLoaded = false; // 批次后缀是否已从库读取

	//带事务的连接
	std::shared_ptr<ormpp::dbng<ormpp::mysql>> conn = nullptr;

	std::unique_ptr<ISequence> snGenPtr = nullptr;
	std::unique_ptr<ISequence> lotGenPtr = nullptr;
};

/// @brief 策略实现入口统一判空：空指针直接抛异常，由上层捕获转业务错误。
inline void ensureGenLabelData(const GenLabelData* pGenData)
{
	if (nullptr == pGenData)
		throw std::runtime_error("标签生成器入参为空");
}

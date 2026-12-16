#pragma once
#include "Strategy/CustomerPn/ICustomerPn.h"
#include "Strategy/CustomerPo/ICustomerPo.h"
#include "Strategy/DateCode/IDateCode.h"
#include "Strategy/Lot/ILot.h"
#include "Strategy/UdePn/IUdePn.h"
#include "Strategy/Qty/IQty.h"
#include "Strategy/Sn/ISn.h"
#include "Strategy/ProdDate/IProdDate.h"

/// @brief 策略包：按客户配置装配的 8 种标签生成策略。
///
/// 由 CustomerProfile 工厂在首次请求时创建，同一实例跨请求只读共享。
/// 可变状态（如 sn/lot 当前值）在 GenLabelData 中按请求隔离。
struct StrategyBundle
{
	std::unique_ptr<ICustomerPn> customerPnPtr;  ///< 客户料号策略
	std::unique_ptr<ICustomerPo> customerPoPtr;  ///< 客户 PO 策略
	std::unique_ptr<IDateCode> dateCodePtr;      ///< 日期码策略
	std::unique_ptr<ILot> lotPtr;                ///< 批号策略
	std::unique_ptr<IUdePn> udePtr;              ///< UDE 料号策略
	std::unique_ptr<IQty> qtyPtr;                ///< 数量策略
	std::unique_ptr<IProdDate> prodDatePtr;      ///< 生产日期策略
	std::unique_ptr<ISn> snPtr;                  ///< 流水号策略
};

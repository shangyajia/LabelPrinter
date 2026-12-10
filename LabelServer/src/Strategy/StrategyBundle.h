#pragma once
#include "Strategy/CustomerPn/ICustomerPn.h"
#include "Strategy/CustomerPo/ICustomerPo.h"
#include "Strategy/DateCode/IDateCode.h"
#include "Strategy/Lot/ILot.h"
#include "Strategy/UdePn/IUdePn.h"
#include "Strategy/Qty/IQty.h"
#include "Strategy/Sn/ISn.h"

struct StrategyBundle 
{
	std::unique_ptr<ICustomerPn> customerPnPtr = nullptr;
	std::unique_ptr<ICustomerPo> customerPoPtr = nullptr;
	std::unique_ptr<IDateCode> dateCodePtr = nullptr;
	std::unique_ptr<ILot> lotPtr = nullptr;
	std::unique_ptr<IUdePn> udePtr = nullptr;
	std::unique_ptr<IQty> qtyPtr = nullptr;
	std::unique_ptr<ISn> snPtr = nullptr;
};
#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/PrintedQtyRec.h"

class PrintedQtyRecService
{
public:	
	/// @brief 使用调用方传入的连接插入（同一事务内）
	template<typename C>
	bool insertPrintedQty(const C& c, const PrintedQtyRec& rec)
	{
		return c->insert(rec) > 0;
	}
};

class PrintedQtyRecServiceFac
{
public:
	PrintedQtyRecServiceFac()
	{
		IocContainer::RegisterSimple<PrintedQtyRecService>();
	}
};

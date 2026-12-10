#include "PrintedQtyRecService.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

// 非事务版本已移除（无调用点）。打印数量必须与标签记录、流水号处于同一事务，
// 只能使用 PrintedQtyRecService.h 中的 insertPrintedQty(conn, ...) 模板重载。
// 本文件只保留 IOC 注册的全局 Fac 对象。
PrintedQtyRecServiceFac printedQtyRecServiceFac;

#include "LabelVarService.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

// 非事务版本已移除（无调用点）。生成标签时必须复用外层事务连接，
// 只能使用 LabelVarService.h 中的 getLabelVar(conn, ...) 模板重载。
// 本文件只保留 IOC 注册的全局 Fac 对象。
LabelVarServiceFac labelVarServiceFac;

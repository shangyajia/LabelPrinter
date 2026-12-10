#include "GeneratedLabelService.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

// 非事务版本已移除：它们各自从连接池取独立连接，若在生成流程中被误用会绕过
// 外层事务（序列号已推进但标签记录可能提交失败）。所有读写一律走头文件里
// 带 conn 的模板重载，与 LabelGenService 共用同一事务连接。
// 本文件只保留 IOC 注册的全局 Fac 对象。
GeneratedLabelServiceFac generatedLabelServiceFac;

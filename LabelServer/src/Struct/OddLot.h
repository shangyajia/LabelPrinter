#pragma once

#include <string>

#include "dbng.hpp"

// 尾数记录
struct OddLot
{
	std::string woId;         // 工单号
	std::string pkgType;      // 包装类型
	std::string printPkgType; // 打印包装类型
	int capacity = 0;         // 收容数
	int isPrinted = 0;        // 是否已打印
};

REFLECTION_WITH_NAME(OddLot, "odd_lot", woId, pkgType, printPkgType, capacity, isPrinted)

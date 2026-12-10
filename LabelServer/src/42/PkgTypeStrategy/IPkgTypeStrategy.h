#pragma once

#include <vector>
#include "PkgType.h"
#include "Struct/MESWoInfo.h"

/// 解析过程中策略间共享的上下文（承载跨策略依赖）。
struct PkgParseContext
{
	std::string customerId;             // 客户代码（VacuumPack 查库 / Box 记日志）
	std::vector<PackageType> boxes;     // Box 解析结果（Tray 取小箱/大箱数量）
	std::vector<std::string> parsedPn;	// 已识别的料号
};

/// 单个包装类型的识别策略：从 MES 原始包装中识别本类型，返回 0..n 个已打标的 PackageType。
class IPkgTypeStrategy
{
public:
	virtual ~IPkgTypeStrategy() = default;
	virtual void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const = 0;
};

#pragma once

#include <algorithm>
#include <vector>
#include <string>
#include <string_view>
#include "PkgType.h"
#include "Struct/MESWoInfo.h"

/// MES 包装料号前缀常量，避免各策略里散落魔法字符串。
namespace PkgPnPrefix
{
inline constexpr std::string_view Box = "ZPK-6";
inline constexpr std::string_view Reel = "ZPK-3";
inline constexpr std::string_view Tray = "ZPK-1";
inline constexpr std::string_view SoftTray = "ZPK-2";
inline constexpr std::string_view PEOrVacuum = "ZPK-9";
} // namespace PkgPnPrefix

/// 解析过程中策略间共享的上下文（承载跨策略依赖）。
struct PkgParseContext
{
	std::string customerId;            // 客户代码（VacuumPack 查库 / Box 记日志）
	std::vector<PackageType> boxes;    // Box 解析结果（Tray 取小箱/大箱数量）
	std::vector<std::string> parsedPn; // 已识别的料号
};

/// 单个包装类型的识别策略：从 MES 原始包装中识别本类型，返回 0..n 个已打标的 PackageType。
class IPkgTypeStrategy
{
public:
	virtual ~IPkgTypeStrategy() = default;
	virtual void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const = 0;

protected:
	/// @brief 在 MES 包装列表中查找「未被识别」且 Pn 以指定前缀开头的项。
	///
	/// 5 个子类都重复写 `find(parsedPn) == end() && starts_with(prefix)`，
	/// 收归此处后子类只需提供前缀、拿到候选列表。
	static std::vector<PackageType> findUnclaimedByPrefix(const std::vector<PackageType>& mesPkgs,
	                                                      const PkgParseContext& ctx, std::string_view prefix)
	{
		std::vector<PackageType> ret;
		for (const auto& pkg : mesPkgs)
		{
			if (std::find(ctx.parsedPn.begin(), ctx.parsedPn.end(), pkg.Pn) == ctx.parsedPn.end() &&
			    pkg.Pn.starts_with(prefix))
			{
				ret.push_back(pkg);
			}
		}
		return ret;
	}

	/// 检查 PkgParseContext.boxes 中是否已存在指定 pkgType（PEBag 依赖 VacuumPack 先识别）。
	static bool hasPkgType(const PkgParseContext& ctx, PkgType type)
	{
		const std::string_view target = toStr(type);
		for (const auto& box : ctx.boxes)
			if (std::string_view(box.pkgType) == target)
				return true;
		return false;
	}
};

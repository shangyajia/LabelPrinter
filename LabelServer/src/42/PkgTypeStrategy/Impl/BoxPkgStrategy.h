#pragma once

#include <algorithm>
#include "Log.hpp"
#include "../IPkgTypeStrategy.h"

/// 大小箱：Pn 以 ZPK-6 开头，按数量降序，前两个分别为大箱/小箱。
class BoxPkgStrategy : public IPkgTypeStrategy
{
public:
	void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const override
	{
		static const std::string BOX_PN_PREFIX = "ZPK-6";

		std::vector<PackageType> boxes;
		for (const auto& pkg : mesPkgs)
			if (std::find(ctx.parsedPn.begin(), ctx.parsedPn.end(), pkg.Pn) == ctx.parsedPn.end() && pkg.Pn.starts_with(BOX_PN_PREFIX))
				boxes.push_back(pkg);

		// 按数量降序；数量相同时保持 MES 返回顺序，大小箱分配确定
		std::stable_sort(boxes.begin(), boxes.end(),
			[](const PackageType& a, const PackageType& b) { return a.Qty > b.Qty; });

		// MES 返回 3 个以上 ZPK-6 属数据异常，仅前两个生效
		if (boxes.size() > 2)
		{
			Log::saveLog(QString("%1 工单解析出 %2 个 ZPK-6 包装，仅前两个生效（大小箱）")
				.arg(QString::fromStdString(ctx.customerId))
				.arg(boxes.size()), Log::Level::ERR);
			boxes.resize(2);
		}

		if (boxes.size() > 1)
		{
			boxes[0].pkgType = toStr(PkgType::LargeBox);
			boxes[1].pkgType = toStr(PkgType::SmallBox);
			ctx.parsedPn.push_back(boxes[0].Pn);
			ctx.parsedPn.push_back(boxes[1].Pn);
		}
		else if (boxes.size() == 1)
		{
			boxes[0].pkgType = toStr(PkgType::LargeBox);
			ctx.parsedPn.push_back(boxes[0].Pn);
		}

		ctx.boxes.insert(ctx.boxes.end(), boxes.begin(), boxes.end());
	}
};

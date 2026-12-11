#pragma once
#include <algorithm>

#include "../IPkgTypeStrategy.h"

/// Tray：仅 ZPK-1 为硬 Tray，ZPK-1 + ZPK-2 为软 Tray；硬 Tray 数量取小箱数量。
class TrayPkgStrategy : public IPkgTypeStrategy
{
public:
	void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const override
	{
		static const std::string TRAY_PN_PREFIX1 = "ZPK-1";
		static const std::string TRAY_PN_PREFIX2 = "ZPK-2";

		PackageType pkgZPK1;
		PackageType pkgZPK2;
		for (const auto& pkg : mesPkgs)
		{
			if (std::find(ctx.parsedPn.begin(), ctx.parsedPn.end(), pkg.Pn) != ctx.parsedPn.end())
				continue;
			if (pkg.Pn.starts_with(TRAY_PN_PREFIX1))
				pkgZPK1 = pkg;
			else if (pkg.Pn.starts_with(TRAY_PN_PREFIX2))
				pkgZPK2 = pkg;
		}

		if (pkgZPK1.isEmpty()) return;

		PackageType tray = pkgZPK1;
		if (!pkgZPK2.isEmpty())
		{
			tray.pkgType = toStr(PkgType::SoftTray);
			ctx.parsedPn.push_back(pkgZPK1.Pn);
			ctx.parsedPn.push_back(pkgZPK2.Pn);
			ctx.boxes.push_back(tray);
		}
		else
		{
			tray.pkgType = toStr(PkgType::Tray);
			ctx.parsedPn.push_back(pkgZPK1.Pn);
			tray.Qty = 0;

			// 硬 Tray 数量取小箱（优先）或大箱数量
			for (const auto& box : ctx.boxes)
			{
				if (box.pkgType == toStr(PkgType::SmallBox))
				{
					tray.Qty = box.Qty;
					ctx.boxes.push_back(tray);
					return;
				}
			}
			for (const auto& box : ctx.boxes)
			{
				if (box.pkgType == toStr(PkgType::LargeBox))
				{
					tray.Qty = box.Qty;
					break;
				}
			}
			ctx.boxes.push_back(tray);
		}
	}
};

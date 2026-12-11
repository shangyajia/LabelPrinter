#pragma once
#include "../IPkgTypeStrategy.h"

/// 防水袋：Pn 以 ZPK-9 开头。
// VacuumPack 也是以ZPK-9 开头，已识别VacuumPack 不再识别防水袋
class PEBagPkgStrategy : public IPkgTypeStrategy
{
public:
	void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const override
	{
		static const std::string PE_BAG_PN_PREFIX = "ZPK-9";

		if (hasPkgType(ctx, PkgType::VacuumPack)) return;

		for (const auto& pkg : findUnclaimedByPrefix(mesPkgs, ctx, PE_BAG_PN_PREFIX))
		{
			PackageType t = pkg;
			t.pkgType = toStr(PkgType::PEBag);
			ctx.parsedPn.push_back(pkg.Pn);
			ctx.boxes.push_back(t);
			return;
		}
	}
};

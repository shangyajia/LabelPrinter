#pragma once

#include <algorithm>
#include "../IPkgTypeStrategy.h"

/// 卷盘：Pn 以 ZPK-3 开头且单位为 PCS。
class ReelPkgStrategy : public IPkgTypeStrategy
{
public:
	void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const override
	{
		static const std::string REEL_PN_PREFIX = "ZPK-3";
		static const QString REEL_UNIT = "PCS";

		for (const auto& pkg : findUnclaimedByPrefix(mesPkgs, ctx, REEL_PN_PREFIX))
		{
			if (REEL_UNIT == QString::fromStdString(pkg.Unit).trimmed().toUpper())
			{
				PackageType t = pkg;
				t.pkgType = toStr(PkgType::Reel);
				ctx.parsedPn.push_back(pkg.Pn);
				ctx.boxes.push_back(t);
				return;
			}
		}
	}
};

#pragma once

#include <algorithm>

#include "Service/PkgPnService.h"
#include "../IPkgTypeStrategy.h"

/// 真空包装：Pn 命中 pkg_pn 配置表。
class VacuumPkgStrategy : public IPkgTypeStrategy
{
public:
	void parse(const std::vector<PackageType>& mesPkgs, PkgParseContext& ctx) const override
	{
		auto srv = IocContainer::Obj<PkgPnService>();
		const auto& pkgPns = srv->getPkgPn(toStr(PkgType::VacuumPack));
		for (const auto& pkg : mesPkgs)
		{
			if (std::find(ctx.parsedPn.begin(), ctx.parsedPn.end(), pkg.Pn) == ctx.parsedPn.end() &&
			    std::find(pkgPns.begin(), pkgPns.end(), pkg.Pn) != pkgPns.end())
			{
				PackageType t = pkg;
				t.pkgType = toStr(PkgType::VacuumPack);
				ctx.parsedPn.push_back(pkg.Pn);
				ctx.boxes.push_back(t);
				return;
			}
		}
	}
};

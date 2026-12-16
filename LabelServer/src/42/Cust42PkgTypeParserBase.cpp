#include "Cust42PkgTypeParserBase.h"
#include "42/PkgTypeStrategy/Impl/BoxPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/VacuumPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/ReelPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/TrayPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/PEBagPkgStrategy.h"

#pragma execution_character_set("utf-8")

namespace
{
	/// 策略均无状态，进程内复用同一组实例，避免每次构造 Parser 都重复分配。
	const std::vector<std::unique_ptr<IPkgTypeStrategy>>& strategies()
	{
		static const std::vector<std::unique_ptr<IPkgTypeStrategy>> inst = []() {
			std::vector<std::unique_ptr<IPkgTypeStrategy>> v;
			// 顺序即识别优先级（Box 需在 Tray 之前，供 Tray 取大小箱数量）
			// Vacuum 与 PEBag 都是以 ZPK-9 开头，Vacuum 有维护 DB 先识别 Vacuum 再识别 PEBag
			v.push_back(std::make_unique<BoxPkgStrategy>());
			v.push_back(std::make_unique<VacuumPkgStrategy>());
			v.push_back(std::make_unique<ReelPkgStrategy>());
			v.push_back(std::make_unique<TrayPkgStrategy>());
			v.push_back(std::make_unique<PEBagPkgStrategy>());
			return v;
		}();
		return inst;
	}
}

Cust42PkgTypeParserBase::Cust42PkgTypeParserBase(const std::string& custId)
	: customerID(custId)
{
}

QStringList Cust42PkgTypeParserBase::getWoPackageTypes(std::vector<PackageType>& PackageTypes)
{
	PkgParseContext ctx;
	ctx.customerId = customerID;

	QStringList lst;
	for (const auto& strategy : strategies())
	{
		strategy->parse(PackageTypes, ctx);
	}

	for (const auto& pkg : ctx.boxes)
	{
		lst << QString::fromStdString(pkg.pkgType);
	}

	PackageTypes = std::move(ctx.boxes);
	return lst;
}

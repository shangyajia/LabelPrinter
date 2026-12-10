#include "Cust42PkgTypeParserBase.h"
#include "42/PkgTypeStrategy/Impl/BoxPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/VacuumPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/ReelPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/TrayPkgStrategy.h"
#include "42/PkgTypeStrategy/Impl/PEBagPkgStrategy.h"

#pragma execution_character_set("utf-8")

Cust42PkgTypeParserBase::Cust42PkgTypeParserBase(const std::string& custId)
	: customerID(custId)
{
	// 顺序即识别优先级（Box 需在 Tray 之前，供 Tray 取大小箱数量）
	//Vacuum与PEBag 都是以ZPK-9 开头，Vacuum有维护DB先识别Vacuum再识别PEBag
	_strategies.push_back(std::make_unique<BoxPkgStrategy>());
	_strategies.push_back(std::make_unique<VacuumPkgStrategy>());
	_strategies.push_back(std::make_unique<ReelPkgStrategy>());
	_strategies.push_back(std::make_unique<TrayPkgStrategy>());
	_strategies.push_back(std::make_unique<PEBagPkgStrategy>());
}

Cust42PkgTypeParserBase::~Cust42PkgTypeParserBase()
{
}

QStringList Cust42PkgTypeParserBase::getWoPackageTypes(std::vector<PackageType>& PackageTypes)
{
	PkgParseContext ctx;
	ctx.customerId = customerID;

	
	QStringList lst;
	for (const auto& strategy : _strategies)
	{
		strategy->parse(PackageTypes, ctx);		
	}

	for (const auto& pkg: ctx.boxes)
	{
		lst << QString::fromStdString(pkg.pkgType);
	}
	
	PackageTypes = std::move(ctx.boxes);
	return lst;
}

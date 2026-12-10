#include "Cust42Base.h"

#include "42/Cust42ItemGenBase.h"
#include "42/Cust42PkgTypeParserBase.h"

#include "Service/LabelVarService.h"
#include "Service/OddLotService.h"
#include "Service/OddLotRuleService.h"
#include "IOC/IOC.hpp"
#include "Sequence/SnGen/SnGen.h"
#include "Sequence/LotGen/LotGen.h"


#include "Strategy/StrategyBundle.h"
#include "Strategy/CustomerPn/MESCustomerPn.h"
#include "Strategy/CustomerPo/MESCustomerPo.h"
#include "Strategy/DateCode/MESDateCode.h"
#include "Strategy/Lot/LotYYYYMMDD.h"
#include "Strategy/UdePn/MESUdePn.h"
#include "Strategy/Qty/MESQty.h"
#include "Strategy/Sn/SupplierCodeYYMM36.h"

#include <QJsonObject>
#include <QJsonArray>
#include <algorithm>
#include <numeric>

#pragma execution_character_set("utf-8")

namespace
{
	/// 单次请求最多生成张数上限（含尾数行）。与 LabelGenService 前置估算一致，这里做最终校验。
	constexpr int kMaxLabelCount = 20000;

	/// 36 进制流水号合法性：只允许 0-9 / A-Z，且非空
	bool isLegalSn36(const std::string& s)
	{
		if (s.empty()) return false;
		for (const char c : s)
		{
			if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')))
				return false;
		}
		return true;
	}

	/// 按配置组装策略包：标准组合打底，配置填了哪个槽就替换哪个槽。
	std::shared_ptr<StrategyBundle> makeBundle(const PkgStrategies& cfg)
	{
		auto bundle = std::make_shared<StrategyBundle>(StrategyBundle{
			std::make_unique<MESCustomerPn>(),
			std::make_unique<MESCustomerPo>(),
			std::make_unique<MESDateCode>(),
			std::make_unique<LotYYYYMMDD>(),
			std::make_unique<MESUdePn>(),
			std::make_unique<MESQty>(),
			cfg.makeSn ? cfg.makeSn() : std::unique_ptr<ISn>(std::make_unique<SupplierCodeYYMM36>()),
			});

		if (cfg.makeLot)
			bundle->lotPtr = cfg.makeLot();

		return bundle;
	}
}

Cust42Base::Cust42Base(const std::string& customerId, const CustomerProfile& profile)
	: _pkgTypeParser(std::make_unique<Cust42PkgTypeParserBase>(customerId))
{
	// 每个包装方式一条配置，逐条装配；重复包装类型会被 Registry::add 拒绝。
	for (const auto& cfg : profile)
	{
		auto bundle = makeBundle(cfg);
		_itemGenMapper.add(cfg.pkg, [b = std::move(bundle)]() { return std::make_unique<Cust42ItemGenBase>(b); });
	}
}

Cust42Base::~Cust42Base()
{
}

QStringList Cust42Base::getWoPackageTypes(std::vector<PackageType>& PackageTypes)
{
	return _pkgTypeParser->getWoPackageTypes(PackageTypes);
}

bool Cust42Base::oddLot(GenLabelData& genLabelData, int curPkgQty, int printPkgQty, int lessThanQty, const std::string& printPkgType, OddLotQty& result)
{
	// 规则指向自身属配置错误（尾数行会被立即读回消费、双重扣减），视为无尾数
	if (printPkgType == genLabelData.packageType.pkgType) return true;

	//打印数量大于收容数才有尾数
	if (genLabelData.batchQty < printPkgQty) return true;

	const int oddLotQty = genLabelData.batchQty % printPkgQty;

	//向上取整，避免浮点精度问题
	const int qty = static_cast<int>(std::ceil(static_cast<double>(oddLotQty) / static_cast<double>(curPkgQty)));
	if (0 == qty || qty >= lessThanQty) return true;

	const int labelQty = oddLotQty / curPkgQty;
	const int remainQty = oddLotQty % curPkgQty;

	std::vector<OddLot> oddLots;
	for (int i = 0; i < labelQty; i++)
	{
		OddLot oddLot;
		oddLot.woId = genLabelData.WoId;
		oddLot.printPkgType = printPkgType;
		oddLot.pkgType = genLabelData.packageType.pkgType;
		oddLot.capacity = curPkgQty;
		oddLots.push_back(oddLot);
	}
	if (remainQty > 0)
	{
		OddLot oddLot;
		oddLot.woId = genLabelData.WoId;
		oddLot.printPkgType = printPkgType;
		oddLot.pkgType = genLabelData.packageType.pkgType;
		oddLot.capacity = remainQty;
		oddLots.push_back(oddLot);
	}

	result.labelQty = labelQty;
	result.mtlQty = labelQty * curPkgQty + remainQty;

	auto srv = IocContainer::Obj<OddLotService>();
	return srv->insertOddLot(genLabelData.conn, oddLots);

}

std::vector<int> Cust42Base::_printPkgQty(GenLabelData& genLabelData, std::string& error)
{
	std::vector<int> result;

	// 尾数读写复用调用方事务连接，失败由 TxGuard 统一回滚，避免孤儿数据。
	if (nullptr == genLabelData.conn)
	{
		error = "数据库连接不可用";
		return result;
	}
	auto oddLotSrv = IocContainer::Obj<OddLotService>();

	auto srv = IocContainer::Obj<OddLotRuleService>();
	// 复用事务连接查询（池满返回空会被误报"未维护尾数规则"）
	const auto& vec =  srv->getOddLotRule(genLabelData.conn, genLabelData.CustomerId, genLabelData.UdePn);
	if (vec.empty())
	{
		error = "未维护尾数规则:" + genLabelData.CustomerId;
		return result;
	}
	const auto& it = std::find(vec.begin(),vec.end(), genLabelData.packageType.pkgType);
	const int qty = genLabelData.packageType.Qty;

	int normalQty = genLabelData.batchQty;	

	if (it != vec.end())
	{
		int printPkgQty = 0;
		for (const auto& p : genLabelData.PackageTypes)
		{
			if (p.pkgType == it->printPkgType)
			{
				printPkgQty = p.Qty;
				break;
			}
		}
		// 未维护收容数时取模会 SIGFPE，需拦截
		if (printPkgQty <= 0)
		{
			error = "尾数规则配置的打印包装类型未维护收容数:" + it->printPkgType;
			return result;
		}

		OddLotQty oddLotResult;
		bool bRet = oddLot(genLabelData, qty, printPkgQty, it->lessThanQty, it->printPkgType, oddLotResult);
		if (!bRet)
		{
			error = "保存尾数记录失败:" + genLabelData.WoId;
			return result;
		}		
		normalQty -= oddLotResult.mtlQty;

	}

	// 加载未打印尾数并在同事务内锁定标记，防止并发/重打重复消费
	const auto& oddLots = oddLotSrv->getOddLot(genLabelData.conn, genLabelData.WoId, genLabelData.packageType.pkgType);

	int sum = std::accumulate(oddLots.begin(), oddLots.end(), 0, [](int sum, const OddLot& o) { return sum + o.capacity; });
	normalQty -= sum;


	long long cnt64 = (static_cast<long long>(normalQty) + qty - 1) / qty;
	int cnt = static_cast<int>(cnt64);


	
	int packageQty = 0;
	for (int i = 0; i < cnt; i++)
	{
		// 末张按扣除尾数后的件数计算
		const int remain = normalQty - i * qty;
		packageQty = remain < qty ? remain : qty;
		result.push_back(packageQty);
	}

	
	for (const auto& oddLot: oddLots)
	{
		result.push_back(oddLot.capacity);
	}

	if (!oddLots.empty()
		&& !oddLotSrv->consumeOddLot(genLabelData.conn, genLabelData.WoId, genLabelData.packageType.pkgType))
	{
		error = "消费尾数记录失败:" + genLabelData.WoId;
		return result;
	}

	return result;
}

QJsonArray Cust42Base::genLabel(GenLabelData& genLabelData, std::string& error)
{
	QJsonArray arr;

	const auto pkg = toPkgType(genLabelData.packageType.pkgType);
	const auto* itemGenFac = pkg ? _itemGenMapper.find(*pkg) : nullptr;
	if (nullptr == itemGenFac)
	{
		error = "未实现的包装类型:" + genLabelData.packageType.pkgType;
		return arr;
	}

	const auto& ptr = (*itemGenFac)();

	// 使用调用方事务内连接查询标签变量
	auto srv = IocContainer::Obj<LabelVarService>();
	const auto& vars = srv->getLabelVar(genLabelData.conn, genLabelData.CustomerId, genLabelData.packageType.pkgType);
	if (vars.empty())
	{
		error = "无标签变量:" + genLabelData.packageType.pkgType;
		return arr;
	}

	// 张数整数上取整；Qty==0 会 SIGFPE、batchQty 过大 int 加法溢出，需拦截
	const int qty = genLabelData.packageType.Qty;
	if (qty <= 0)
	{
		error = "包装数量(Qty)配置非法，必须大于 0：" + genLabelData.packageType.pkgType;
		return arr;
	}

	if (genLabelData.batchQty <= 0)
	{
		error = "打印数量必须大于 0";
		return arr;
	}
	const auto& pkgQtys = _printPkgQty(genLabelData, error);
	if (pkgQtys.empty()) return arr;

	// 最终上限校验（含尾数行；前置估算不含尾数，极端配置下可能略超）
	if (pkgQtys.size() > static_cast<std::size_t>(kMaxLabelCount))
	{
		error = "本次标签张数过多(" + std::to_string(pkgQtys.size())
			+ " 张，上限 " + std::to_string(kMaxLabelCount) + ")，请减小 BatchQty 或分批处理";
		return arr;
	}

	try
	{

		// 重置批号状态（LotGen 懒初始化，GenLabelData 复用残留会导致跨请求串号）
		genLabelData.lotGenPtr.reset();
		genLabelData.lot.clear();
		genLabelData.isUpdateLot = false;

		// 懒加载流水号生成器（无 Sn 变量时跳过，不读库）
		const bool hasSn = std::any_of(vars.begin(), vars.end(),
			[](const auto& v) { return v.varType == "Sn"; });
		if (!_initSnGen(genLabelData, hasSn, error))
			return arr;
		QString ctx;
		for (size_t i = 0, length = pkgQtys.size(); i < length; i++)
		{
			genLabelData.isLastOne = i == length - 1;
			genLabelData.packageQty = pkgQtys[i];
			QJsonObject obj;
			for (const auto& v : vars)
			{
				ctx = QString::fromStdString(ptr->genItem(genLabelData, v.varType));
				obj[QString::fromStdString(v.varType)] = ctx;
			}
			obj["PackageType"] = QString::fromStdString(genLabelData.packageType.pkgType);
			obj["CustomerId"] = QString::fromStdString(genLabelData.CustomerId);
			obj["LineId"] = QString::fromStdString(genLabelData.LineId);
			arr.append(obj);
		}
		

		// 写回流水号与批号
		if (!_writeBackSn(genLabelData, error))
			return arr;
		if (!_writeBackLot(genLabelData, error))
			return arr;
	}
	catch (const std::exception& e)
	{
		error = e.what();
	}
	return arr;
}

bool Cust42Base::_initSnGen(GenLabelData& genLabelData, bool hasSn, std::string& error)
{
	genLabelData.snGenPtr.reset();
	genLabelData.sn.clear();
	genLabelData.isUpdateSn = false;

	if (!hasSn)
		return true;

	genLabelData.snGenPtr = std::make_unique<SnGen>();	

	if (!genLabelData.snGenPtr->init(genLabelData.conn, genLabelData.custCode(), genLabelData.UdePn, genLabelData.prodDate, genLabelData.snRule))
	{
		error = genLabelData.snGenPtr->getLastErr();
		return false;
	}
	genLabelData.sn = genLabelData.snGenPtr->getSequence();
	return true;
}

bool Cust42Base::_writeBackSn(GenLabelData& genLabelData, std::string& error)
{
	// 真空包装不打印流水或流水号不接前序,不更新
	if (!genLabelData.isUpdateSn || "SELF" == genLabelData.snRule)
		return true;

	// 写回前确认 SN 已前进。
	if (genLabelData.sn == genLabelData.snGenPtr->getSequence())
	{
		error = "流水号未前进，请检查 SN 进制规则或 serial_no 当前值";
		return false;
	}
	if (!genLabelData.snGenPtr->updateSequence(genLabelData.conn, genLabelData.sn))
	{
		error = genLabelData.snGenPtr->getLastErr();
		return false;
	}
	return true;
}

bool Cust42Base::_writeBackLot(GenLabelData& genLabelData, std::string& error)
{
	if (!genLabelData.isUpdateLot)
		return true;

	if (nullptr == genLabelData.lotGenPtr)
	{
		error = "批号生成器未初始化";
		return false;
	}
	if (genLabelData.lot == genLabelData.lotGenPtr->getSequence())
	{
		error = "批号未前进，请检查批号进制规则或 lot_no 当前值";
		return false;
	}
	if (!genLabelData.lotGenPtr->updateSequence(genLabelData.conn, genLabelData.lot))
	{
		error = genLabelData.lotGenPtr->getLastErr();
		return false;
	}
	return true;
}

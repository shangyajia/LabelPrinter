#include "LabelGenService.h"

#include <QJsonDocument>
#include <QDate>
#include <QSet>
#include <algorithm>

#include "../IOC/IOC.hpp"

#include "WebService/WebService.hpp"
#include "Config/WSConfig.h"
#include "ILabelGen.h"

#include "Service/CustomerGroupService.h"
#include "Service/PrintedQtyRecService.h"
#include "Service/WoDetailService.h"
#include "Struct/GenLabelData.h"


#include "iguana/json_writer.hpp"
#include "iguana/json_reader.hpp"

#include "connection_pool.hpp"
#include "mysql.hpp"
#include "dbng.hpp"

#include "PkgType.h"

#pragma execution_character_set("utf-8")

using namespace ormpp;

namespace
{
	/// 事务 RAII 守卫：析构时未提交则回滚，防止未决事务随连接归还进池。
	struct TxGuard
	{
		dbng<mysql>* conn;
		bool committed = false;
		~TxGuard()
		{
			if (conn && !committed)
			{
				// 析构函数不允许抛异常，否则会 std::terminate
				try { conn->rollback(); } catch (...) {}
			}
		}
	};

	/// label 线上为 MEDIUMTEXT(16MB)，代码留 8MB 防线；20000 张约 3.6MB，峰值可控。
	constexpr std::size_t kMaxLabelBytes = 8 * 1024 * 1024;
	constexpr int kMaxLabelCount = 20000;
}

LabelGenServiceFac labelGenServiceFac;

bool LabelGenService::genLabel(const std::string& userId, const std::string& woId, const std::string& pkgType, int batchQty, const std::string& prodDate, std::string& errMsg, std::string& labelJson)
{
	// 入口先清空出参，避免上一次错误信息残留
	errMsg.clear();
	labelJson.clear();

	// 统一校验生产日期：日期非法时各策略取日期段会静默变空串，打出缺日期段的错标签。
	if (!QDate::fromString(QString::fromStdString(prodDate), "yyyy-MM-dd").isValid())
	{
		errMsg = "生产日期非法（应为 yyyy-MM-dd）:" + prodDate;
		return false;
	}

	if (batchQty <= 0)
	{
		errMsg = "打印数量必须大于 0";
		return false;
	}

	auto srv = IocContainer::Obj<WoDetailService>();
	MESWoInfo woInfo = srv->getWodetail(woId, errMsg);
	if (!errMsg.empty()) return false;	
	

	auto custGroupSrv = IocContainer::Obj<CustomerGroupService>();
	woInfo.CustomerGroup = custGroupSrv->getCustomerGroup(woInfo.CustomerId);

	
	std::shared_ptr<ILabelGen> labelGen = LabelGenFac::CreateLabelGen(woInfo.CustomerId);
	if (!labelGen)
	{
		errMsg = "无法生成:" + woInfo.CustomerId + " 标签";
		return false;
	}

	// 获取工单包装方式（会改写 woInfo.PackageTypes 的包装类型）
	QStringList mesPkgTypes = labelGen->getWoPackageTypes(woInfo.PackageTypes);

	if (mesPkgTypes.isEmpty())
	{
		errMsg = "MES无包装规则";
		return false;
	}
	
	std::string snRule;
	QStringList pkgRules = _getPkgRule(woInfo.CustomerId, mesPkgTypes, snRule);

	if (pkgRules.empty())
	{
		QStringList pkgTypesZH;
		for (const auto& type : mesPkgTypes)
		{
			pkgTypesZH << QString::fromStdString(toZH(type.toStdString()));
		}

		errMsg =  QString("无包装规则:%1").arg(pkgTypesZH.join(",")).toStdString();
		return false;
	}	

	QString curPkgType = QString::fromStdString(pkgType);
	QString nextPkgType;	

	// 以下全部在同一事务内完成：读包装进度(FOR UPDATE)、推进流水号、保存标签与 PO 数量，失败整体回滚。
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)
	{
		errMsg = "获取数据库连接失败";
		return false;
	}
	conn_guard guard(conn);
	if (!conn->begin())
	{
		errMsg = "开启事务失败";
		return false;
	}
	TxGuard txGuard{ conn.get() };
	
	
	auto snSrv = IocContainer::Obj<SerialNoService>();
	
	std::string custCode = woInfo.custCode();

	if (!snSrv->lockSerialNo(conn, custCode, woInfo.UdePn))
	{
		errMsg = "未配置流水号:" + custCode + "," + woInfo.UdePn;
		return false;
	}

	// 批号入口锁（不检查返回值）：Lot36 客户锁 lot_no 行串行化批号读改写；日期批号客户不碰 lot_no，锁不到行属正常。
	// FOR UPDATE 无匹配行时仍留 gap 锁，忽略返回值安全。
	auto lotSrv = IocContainer::Obj<LotNoService>();
	lotSrv->lockLotNo(conn, custCode, woInfo.UdePn);

	// 检查当前包装类型（FOR UPDATE 锁定进度记录，消除检查-写入竞态）
	QString lastUserId;
	bool bRet = _checkPkgType(conn, woInfo.CustomerId, woInfo.UdePn, pkgRules, curPkgType, nextPkgType, lastUserId);
	if (!bRet)
	{
		errMsg = QString("标签%1未打印完,下一标签:%2").arg(lastUserId).arg(toZH(curPkgType.toStdString())).toStdString();
		return false;
	}
	
	PackageType packageType;
	for (const auto& p : woInfo.PackageTypes)
	{
		if (QString::fromStdString(p.pkgType) == curPkgType)
		{
			packageType = p;
			break;
		}
	}

	if (packageType.Qty <= 0)
	{
		errMsg = "包装数量错误:" + std::to_string(packageType.Qty);
		return false;
	}

	// 前置预估张数，避免大批量时内存峰值与 SN 推进已发生。
	const long long labelCount = (static_cast<long long>(batchQty) + packageType.Qty - 1) / packageType.Qty;
	if (labelCount > kMaxLabelCount)
	{
		errMsg = "本次标签张数过多(" + std::to_string(labelCount) + " 张，上限 "
			+ std::to_string(kMaxLabelCount) + ")，请减小 BatchQty 或分批处理";
		return false;
	}

	GenLabelData genLabelData(woInfo);
	genLabelData.packageType = packageType;
	genLabelData.prodDate = prodDate;
	genLabelData.batchQty = batchQty;
	genLabelData.isLastBatch = nextPkgType.isEmpty();
	genLabelData.snRule = snRule;
	genLabelData.conn = conn;	

	QJsonArray jsonArr = labelGen->genLabel(genLabelData, errMsg);
	
	if (!errMsg.empty()) return false;

	QJsonDocument doc(jsonArr);
	QString jsonStr = doc.toJson(QJsonDocument::Compact);
	// 序列化结果通过出参返回，避免二次序列化
	labelJson = jsonStr.toStdString();

	// 字节数兜底：超长会被 MySQL 非严格模式静默截断（数据损坏），写入前拦截。
	if (labelJson.size() > kMaxLabelBytes)
	{
		errMsg = "本次标签数据过大(" + std::to_string(labelJson.size())
			+ " 字节)，请减小 BatchQty 或分批处理";
		return false;
	}

	GeneratedLabel genLabel;
	genLabel.customerCode = woInfo.CustomerId;
	genLabel.udePn = woInfo.UdePn;
	genLabel.pkgType = pkgType;
	genLabel.nextPkgType = nextPkgType.toStdString();
	genLabel.batchQty = batchQty;
	genLabel.labelQty = jsonArr.count();
	genLabel.printUserId = userId;
	genLabel.label = labelJson;
	genLabel.pkgTypes = pkgRules.join(", ").toStdString();
	
	bRet = _saveGenedLabel(conn, genLabel);
	
	if (!bRet)
	{
		errMsg = "保存生成的标签失败";
		return false;
	}

	if (nextPkgType.isEmpty())
	{
		auto printedSrv = IocContainer::Obj<PrintedQtyRecService>();
		PrintedQtyRec rec;
		rec.customerCode = woInfo.CustomerId;
		rec.customerPo = woInfo.CustomerPo;
		rec.udePn = woInfo.UdePn;
		rec.qty = batchQty;

		bRet = printedSrv->insertPrintedQty(conn, rec);
		if (!bRet)
		{
			errMsg = "保存打印PO数量失败";
			return false;
		}
	}

	if (!conn->commit())
	{
		errMsg = "提交事务失败";
		return false;
	}
	txGuard.committed = true;

	return true;
	
}

//bool LabelGenService::_isPkgTypeSame(const QStringList& rules, QStringList lst)
//{
//	QStringList ruleLst = rules;
//
//	if (ruleLst.size() != lst.size()) return false;	
//
//	ruleLst.sort();
//	lst.sort();
//	// 比较排序后列表，避免 join 的歧义碰撞（如 ["A","BC"] 与 ["AB","C"]）
//	return ruleLst.join(",") == lst.join(",");
//}


//QStringList LabelGenService::_getPkgRule(const std::string& custId, const QStringList& mesPkgTypes)
//{
//	auto srv = IocContainer::Obj<PkgRuleService>();
//	const auto& vec = srv->getPkgRule(custId);	
//
//	for (const auto& rule : vec)
//	{
//		QStringList rulePkgTypes = QString::fromStdString(rule.pkgType).split("#", Qt::SkipEmptyParts);
//		if (QString::fromStdString(rule.pkgType) == mesPkgTypes.join("#"))
//		{
//			return rulePkgTypes;
//		}
//
//		if (_isPkgTypeSame(rulePkgTypes, mesPkgTypes))
//		{
//			return rulePkgTypes;
//		}
//	}
//
//	return QStringList();
//	
//}

QStringList LabelGenService::_getPkgRule(const std::string& custId, const QStringList& mesPkgTypes, std::string& snCmt)
{
	// 命中「MES 包材集合完全包含」且最具体（包材最多）的包装规范。
	const QSet<QString> mesSet(mesPkgTypes.begin(), mesPkgTypes.end());

	auto srv = IocContainer::Obj<PkgRuleService>();
	const auto& vec = srv->getPkgRule(custId);

	QStringList best;
	for (const auto& rule : vec)
	{
		QStringList rulePkgTypes = QString::fromStdString(rule.pkgType).split("#", Qt::SkipEmptyParts);
		if (rulePkgTypes.size() <= best.size()) continue;

		if (std::all_of(rulePkgTypes.begin(), rulePkgTypes.end(),
			[&mesSet](const QString& t) { return mesSet.contains(t); }))
		{
			best = rulePkgTypes;
			snCmt = rule.snCmt;
		}
	}

	return best;
}


bool LabelGenService::_checkPkgType(const std::shared_ptr<ormpp::dbng<ormpp::mysql>>& conn, const std::string& custId, const std::string& udePn, const QStringList& pkgRules, QString& curPkgType, QString& nextPkgType, QString& lastUserId)
{
	if (pkgRules.isEmpty()) return false;
		

	auto genedSrv = IocContainer::Obj<GeneratedLabelService>();
	GeneratedLabelProgress genedLabel = genedSrv->getNextPkgTypeForUpdate(conn, custId, udePn);

	lastUserId = QString::fromStdString(genedLabel.printUserId);
	if (genedLabel.nextPkgType.empty())
	{
		if (curPkgType != pkgRules.front())
		{
			curPkgType = pkgRules.front();
			return false;
		}
	}
	else if (QString genNextPkgType = QString::fromStdString(genedLabel.nextPkgType); genNextPkgType != curPkgType)
	{
		curPkgType = genNextPkgType;
		return false;
	}
	
	int idx = pkgRules.indexOf(curPkgType);
	if (-1 == idx) return false;

	nextPkgType = idx == pkgRules.size() -1 ? "" : pkgRules.at(idx + 1);	

	return true;
}

bool LabelGenService::_saveGenedLabel(const std::shared_ptr<ormpp::dbng<ormpp::mysql>>& conn, const GeneratedLabel& genLabel)
{
	auto genedSrv = IocContainer::Obj<GeneratedLabelService>();
	return genedSrv->insertGeneratedLabel(conn, genLabel);
}
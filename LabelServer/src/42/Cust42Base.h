#pragma once

#include <functional>
#include <memory>
#include <string>

#include "ILabelGen.h"
#include "42/CustomerProfile.h"
#include "PkgType.h"
#include "IItemGen.h"
#include "IPkgTypeParser.h"
#include "Registry.hpp"

/// @brief 42 客户体系唯一的标签生成器。
///

/// 现在同一个实现 + 不同的配置数据，客户数量与类数量解耦。

struct OddLotQty
{
	int labelQty = 0;
	int mtlQty = 0;
};

class Cust42Base : public ILabelGen
{
public:
	/// @param customerId 用于查询包装类型规则（label 规则表按客户区分）
	/// @param profile    该客户支持的包装类型及各自的策略
	Cust42Base(const std::string& customerId, const CustomerProfile& profile);
	~Cust42Base() override;

	QJsonArray genLabel(GenLabelData& genLabelData, std::string& error) override;

	QStringList getWoPackageTypes(std::vector<PackageType>& PackageTypes) override;

private:
	bool oddLot(GenLabelData& genLabelData,int curPkgQty, int printPkgQty,int lessThanQty,const std::string& printPkgType, OddLotQty& result);

	//获取包装数量
	std::vector<int> _printPkgQty(GenLabelData& genLabelData,std::string& error);

	// 懒加载流水号生成器并读库（无 Sn 变量时跳过）
	bool _initSnGen(GenLabelData& genLabelData, bool hasSn, std::string& error);

	// 写回流水号（真空包装等未更新时直接返回 true）
	bool _writeBackSn(GenLabelData& genLabelData, std::string& error);

	// 写回批号（Lot36 逐张递增后末尾写回）
	bool _writeBackLot(GenLabelData& genLabelData, std::string& error);

	// 包装类型 -> 标签生成器；只含 profile 里声明过的类型，
	// 未声明的类型在 genLabel 里报"未实现的包装类型:X"
	Registry<PkgType, std::function<std::unique_ptr<IItemGen>()>> _itemGenMapper;

	// 按 customerId 创建，构造后恒非空
	std::unique_ptr<IPkgTypeParser> _pkgTypeParser;
};

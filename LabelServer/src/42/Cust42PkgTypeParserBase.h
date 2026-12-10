#pragma once

#include <memory>
#include <string>
#include <vector>

#include <QStringList>

#include "IPkgTypeParser.h"
#include "42/PkgTypeStrategy/IPkgTypeStrategy.h"

/// 42 客户体系的包装类型解析器：按注册顺序依次运行各包装类型识别策略。
class Cust42PkgTypeParserBase : public IPkgTypeParser
{
public:
	explicit Cust42PkgTypeParserBase(const std::string& custId);
	~Cust42PkgTypeParserBase() override;

	QStringList getWoPackageTypes(std::vector<PackageType>& PackageTypes) override;

private:
	std::string customerID;

	/// 顺序即识别优先级（Box 需在 Tray 之前，供 Tray 取大小箱数量）。
	std::vector<std::unique_ptr<IPkgTypeStrategy>> _strategies;
};

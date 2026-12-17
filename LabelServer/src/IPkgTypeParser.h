#pragma once

#include <QStringList>
#include <memory>
#include "Struct/MESWoInfo.h"

class IPkgTypeParser
{
public:
	IPkgTypeParser() = default;
	virtual ~IPkgTypeParser() = default;

	// 获取工单包装方式
	virtual QStringList getWoPackageTypes(std::vector<PackageType>& PackageTypes) = 0;
};

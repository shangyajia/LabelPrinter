#pragma once
#include <string>
#include <memory>
#include "Struct/MESWoInfo.h"

#include "mysql.hpp"
#include "dbng.hpp"

#include <QJsonArray>
#include "Struct/GenLabelData.h"

class ILabelGen
{
public:
	ILabelGen() = default;
	virtual ~ILabelGen() = default;

	/// 生成标签。conn 为外层(LabelGenService)已开启事务的数据库连接，
	/// 实现内部只使用该连接读写，不得自行 begin/commit/rollback。
	virtual QJsonArray genLabel(GenLabelData& genLabelData, std::string& error) = 0;

	//获取工单包装方式
	virtual QStringList getWoPackageTypes(std::vector<PackageType>& PackageTypes) = 0;
};


class LabelGenFac
{
public:
	/// @brief 按客户 ID 获取标签生成器（按 customerId 缓存，进程内共享只读实例）。
	/// @return 客户未注册时返回 nullptr。
	static std::shared_ptr<ILabelGen> CreateLabelGen(const std::string& customerId);
};

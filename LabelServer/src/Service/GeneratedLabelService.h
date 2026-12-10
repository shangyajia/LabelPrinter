#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/GeneratedLabel.h"

class GeneratedLabelService
{
public:

	/// @brief 使用调用方传入的连接读取最新包装进度，并加 FOR UPDATE 行锁。
	///        与"插入新记录"放进同一事务后，可消除并发下"查询-判断-写入"的竞态窗口。
	///        注意：必须用不含 label 大字段的 GeneratedLabelProgress 投影查询，
	///        否则 label 超过 ormpp 的 64KB 结果缓冲时整行结果会静默变空(见 Struct/GeneratedLabel.h)。
	template<typename C>
	GeneratedLabelProgress getNextPkgTypeForUpdate(const C& c, const std::string& custId, const std::string& udePn)
	{
		std::string sql = "where customerCode = ? AND udePn = ? ORDER BY id desc limit 1 FOR UPDATE";
		const auto& vec = c->query_s<GeneratedLabelProgress>(sql, custId, udePn);
		if (vec.empty()) return GeneratedLabelProgress();
		return vec.front();
	}

	/// @brief 使用调用方传入的连接插入（同一事务内）
	template<typename C>
	bool insertGeneratedLabel(const C& c, const GeneratedLabel& label)
	{
		return c->insert(label) > 0;
	}
};

class GeneratedLabelServiceFac
{
public:
	GeneratedLabelServiceFac()
	{
		IocContainer::RegisterSimple<GeneratedLabelService>();
	}
};

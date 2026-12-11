#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/SerialNoUpdatePerBatch.h"



class SerialNoUpdatePerBatchService
{
public:

	template<typename C>
	std::vector<SerialNoUpdatePerBatch>  getSerialNo(const C& c, const std::string& custId, const std::string& udePn)
	{
		// 等值命中唯一行，FOR UPDATE 行锁随外层事务持有到 COMMIT；首批无行返回空，由 insertSerialNo 建行。
		std::string sql = "customerCode = ? AND udePn = ? FOR UPDATE";

		return c->query_s<SerialNoUpdatePerBatch>(sql, custId, udePn);
	}

	/// 只对该客户+料号加排他锁（UNIQUE KEY 精确锁单行）。false=尚未配置流水号。
	template<typename C>
	bool lockSerialNo(const C& c, const std::string& custId, const std::string& udePn)
	{
		std::string sql = "customerCode = ? AND udePn = ? FOR UPDATE";

		return !c->query_s<SerialNoUpdatePerBatch>(sql, custId, udePn).empty();
	}

	/// 写回批次流水号：行存在 UPDATE，首批无行 INSERT。
	/// WHERE 值先过 isPlainIdentifier 校验（同 SerialNoService），杜绝注入。
	template<typename C>
	bool insertSerialNo(const C& c, const SerialNoUpdatePerBatch& sn)
	{
		if (!sqlutil::isPlainIdentifier(sn.customerCode)
			|| !sqlutil::isPlainIdentifier(sn.udePn))
			throw std::runtime_error("insertSerialNo(batch): 非法标识字符, customerCode=" + sn.customerCode);

		const std::string where = "customerCode = '" + sn.customerCode + "'"
			+ " AND udePn = '" + sn.udePn + "'";

		if (c->template update_s<&SerialNoUpdatePerBatch::sn>(sn, where) > 0)
		{
			return true;
		}

		// 0 行 = 首批建行。INSERT 失败（含唯一键冲突）返回非正值。
		return c->insert(sn) > 0;
	}
};

class SerialNoUpdatePerBatchServiceFac
{
public:
	SerialNoUpdatePerBatchServiceFac()
	{
		IocContainer::RegisterSimple<SerialNoUpdatePerBatchService>();
	}
};

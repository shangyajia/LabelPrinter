#pragma once

#include <string>
#include <string_view>
#include <vector>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/SerialNo.h"

class SerialNoService
{
public:   

	template<typename C>
	std::vector<SerialNo>  getSerialNo(const C& c, const std::string& custId, const std::string& udePn,const std::string& cycleRule,const std::string& cycleKey)
	{

		// ORDER BY (udePn = ?) DESC 让专属行稳定排在 ALL 兜底行之前。
		std::string sql = "customerCode = ? AND cycleRule = ? AND cycleKey = ?  AND (udePn = ? OR udePn = ?) ORDER BY (udePn = ?) DESC FOR UPDATE";

		return c->query_s<SerialNo>(sql, custId, cycleRule, cycleKey, udePn, "ALL", udePn);
	}

	/// 只对该客户+料号的流水号行加排他锁，串行化"读进度->判断->写入"。按 (customerCode, udePn) 锁住该料号所有周期行。
	/// false=尚未配置流水号（后续取号会失败回滚，不会走到 INSERT）。
	template<typename C>
	bool lockSerialNo(const C& c, const std::string& custId, const std::string& udePn)
	{
		std::string sql = "customerCode = ? AND (udePn = ? OR udePn = ?) FOR UPDATE";

		return !c->query_s<SerialNo>(sql, custId, udePn, "ALL").empty();
	}

	template<typename C>
	bool insertSerialNo(const C& c, const SerialNo& sn)
	{
		// 勿用 replace(推高 AUTO_INCREMENT、断链 log) 与 update(ormpp conflict key bug 生成 ``=?，见 SqlUtil.h)。
		// 用 update_s 只 SET sn、userId，id 保持不变，updateAt 由 ON UPDATE CURRENT_TIMESTAMP 刷新。
		const std::string where = "customerCode = " + sqlutil::quote(sn.customerCode)
			+ " AND udePn = " + sqlutil::quote(sn.udePn)
			+ " AND cycleRule = " + sqlutil::quote(sn.cycleRule)
			+ " AND cycleKey = " + sqlutil::quote(sn.cycleKey);
		if (c->template update_s<&SerialNo::sn, &SerialNo::userId>(sn, where) > 0)
			return true;

		// 周期切换后该行尚不存在（UPDATE 影响 0 行），按新周期键 INSERT 起始行。
		// 唯一键须为 (customerCode, udePn, cycleRule, cycleKey)，否则跨周期 INSERT 撞键。
		return c->insert(sn) > 0;
	}
};

class SerialNoServiceFac
{
public:
	SerialNoServiceFac()
	{
		IocContainer::RegisterSimple<SerialNoService>();
	}
};

#pragma once

#include <string>
#include <string_view>
#include <tuple>
#include <vector>
#include <stdexcept>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/SerialNo.h"
#include "Utils.hpp"
#include "Const.h"

/// @brief 流水号数据访问服务：读进度、写回、加行锁。
class SerialNoService
{
public:
	/// @brief 读取当前周期的流水号行（FOR UPDATE 行锁）。
	/// @param custId    客户代码
	/// @param udePn     料号（专属行优先，ALL 兜底）
	/// @param cycleRule 更新规则（Y/M/D）
	/// @param cycleKey  周期键（由 prodDate 计算）
	template <typename C>
	std::vector<SerialNo> getSerialNo(const C& c, const std::string& custId, const std::string& udePn,
	                                  const std::string& cycleRule, const std::string& cycleKey)
	{
		// ORDER BY (udePn = ?) DESC 让专属行稳定排在 ALL 兜底行之前。
		std::string sql = "customerCode = ? AND cycleRule = ? AND cycleKey = ? AND (udePn = ? OR udePn = ?) ORDER BY "
		                  "(udePn = ?) DESC FOR UPDATE";

		return c->query_s<SerialNo>(sql, custId, cycleRule, cycleKey, udePn, std::string(ALL), udePn);
	}

	// 序列号中料号是否以ALL记录
	template <typename C> bool serialNoPnIsALL(const C& c, const std::string& custId)
	{
		std::string sql = "SELECT COUNT(*) FROM serial_no WHERE customerCode = ? AND udePn = ?";
		const auto ret = c->query_s<std::tuple<int>>(sql, custId, std::string(ALL));
		return !ret.empty() && std::get<0>(ret.front()) > 0;
	}

	/// 只对该客户+料号的流水号行加排他锁，串行化"读进度->判断->写入"。按 (customerCode, udePn) 锁住该料号所有周期行。
	/// false=尚未配置流水号（后续取号会失败回滚，不会走到 INSERT）。
	template <typename C> bool lockSerialNo(const C& c, const std::string& custId, const std::string& udePn)
	{
		std::string sql = "customerCode = ? AND (udePn = ? OR udePn = ?) FOR UPDATE";

		return !c->query_s<SerialNo>(sql, custId, udePn, std::string(ALL)).empty();
	}

	/// 写回流水号：行存在 UPDATE，新周期 INSERT。
	///
	/// WHERE 值（customerCode/udePn/cycleRule/cycleKey）全部是受控标识符，
	/// 先过 isPlainIdentifier 校验：含引号/反斜杠等危险字符的值直接拒绝，
	/// 从根本上杜绝 SQL 注入，不再依赖手工 quote 转义。
	template <typename C> bool insertSerialNo(const C& c, const SerialNo& sn)
	{
		if (!sqlutil::isPlainIdentifier(sn.customerCode) || !sqlutil::isPlainIdentifier(sn.udePn) ||
		    !sqlutil::isPlainIdentifier(sn.cycleRule) || !sqlutil::isPlainIdentifier(sn.cycleKey))
			throw std::runtime_error("insertSerialNo: 非法标识字符（疑似注入）, customerCode=" + sn.customerCode +
			                         ", udePn=" + sn.udePn + ", cycleRule=" + sn.cycleRule +
			                         ", cycleKey=" + sn.cycleKey);

		// 勿用 replace(推高 AUTO_INCREMENT、断链 log) 与 update(ormpp conflict key bug 生成 ``=?，见 SqlUtil.h)。
		// 用 update_s 只 SET sn、userId，id 保持不变，updateAt 由 ON UPDATE CURRENT_TIMESTAMP 刷新。
		const std::string where = "customerCode = '" + sn.customerCode + "'" + " AND udePn = '" + sn.udePn + "'" +
		                          " AND cycleRule = '" + sn.cycleRule + "'" + " AND cycleKey = '" + sn.cycleKey + "'";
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
	SerialNoServiceFac() { IocContainer::RegisterSimple<SerialNoService>(); }
};

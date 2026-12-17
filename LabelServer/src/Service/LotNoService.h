#pragma once

#include <string>
#include <string_view>
#include <tuple>
#include <vector>
#include <stdexcept>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/LotNo.h"
#include "Utils.hpp"
#include "Const.h"

/// @brief 批号数据访问服务：读进度、写回、加行锁。
class LotNoService
{
public:
	template <typename C>
	std::vector<LotNo> getLotNo(const C& c, const std::string& custId, const std::string& udePn,
	                            const std::string& pkgType, const std::string& cycleRule, const std::string& cycleKey)
	{
		std::string sql = "customerCode = ? AND cycleRule = ? AND cycleKey = ? AND (udePn = ? OR udePn = ?) AND "
		                  "(pkgType = ? OR pkgType = ?) ORDER BY (udePn = ?) DESC FOR UPDATE";

		return c->query_s<LotNo>(sql, custId, cycleRule, cycleKey, udePn, std::string(ALL), pkgType, std::string(ALL),
		                         udePn);
	}

	// 批号中料号是否以ALL记录
	template <typename C> bool lotNoPnIsALL(const C& c, const std::string& custId)
	{
		std::string sql = "SELECT COUNT(*) FROM lot_no WHERE customerCode = ? AND udePn = ?";
		const auto ret = c->query_s<std::tuple<int>>(sql, custId, std::string(ALL));
		return !ret.empty() && std::get<0>(ret.front()) > 0;
	}

	// 批号中包装类型是否以ALL记录
	template <typename C> bool lotNoPkgTypeIsALL(const C& c, const std::string& custId)
	{
		std::string sql = "SELECT COUNT(*) FROM lot_no WHERE customerCode = ? AND pkgType = ?";
		const auto ret = c->query_s<std::tuple<int>>(sql, custId, std::string(ALL));
		return !ret.empty() && std::get<0>(ret.front()) > 0;
	}

	template <typename C>
	bool lockLotNo(const C& c, const std::string& custId, const std::string& udePn, const std::string& pkgType)
	{
		std::string sql = "customerCode = ? AND (udePn = ? OR udePn = ?) AND (pkgType = ? OR pkgType = ?) FOR UPDATE";

		return !c->query_s<LotNo>(sql, custId, udePn, std::string(ALL), pkgType, std::string(ALL)).empty();
	}

	/// 写回批号：行存在 UPDATE，新周期 INSERT。
	/// WHERE 值全部先过 isPlainIdentifier 校验（同 SerialNoService）。
	template <typename C> bool insertLotNo(const C& c, const LotNo& lotNo)
	{
		if (!sqlutil::isPlainIdentifier(lotNo.customerCode) || !sqlutil::isPlainIdentifier(lotNo.udePn) ||
		    !sqlutil::isPlainIdentifier(lotNo.pkgType) || !sqlutil::isPlainIdentifier(lotNo.cycleRule) ||
		    !sqlutil::isPlainIdentifier(lotNo.cycleKey))
			throw std::runtime_error("insertLotNo: 非法标识字符（疑似注入）, customerCode=" + lotNo.customerCode +
			                         ", udePn=" + lotNo.udePn + ", pkgType=" + lotNo.pkgType +
			                         ", cycleRule=" + lotNo.cycleRule + ", cycleKey=" + lotNo.cycleKey);

		const std::string where = "customerCode = '" + lotNo.customerCode + "'" + " AND udePn = '" + lotNo.udePn + "'" +
		                          " AND pkgType = '" + lotNo.pkgType + "'" + " AND cycleRule = '" + lotNo.cycleRule +
		                          "'" + " AND cycleKey = '" + lotNo.cycleKey + "'";
		if (c->template update_s<&LotNo::lot, &LotNo::userId>(lotNo, where) > 0)
			return true;

		return c->insert(lotNo) > 0;
	}
};

class LotNoServiceFac
{
public:
	LotNoServiceFac() { IocContainer::RegisterSimple<LotNoService>(); }
};

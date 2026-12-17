#pragma once

#include <stdexcept>
#include <string>
#include <tuple>

#include "dbng.hpp"
#include "mysql.hpp"

#include "../IOC/IOC.hpp"

class SupplierCodeService
{
public:
	/// @brief 复用调用方的事务连接查询。
	///        SN 策略在 genLabel 事务内调用，若再从池里另取连接，
	///        池满时 get() 阻塞数秒后返回空串，会被误抛成"供应商代码为空!"
	///        （与 SnUpdateRuleService 注释记录的历史问题同源）。
	template <class Conn> std::string getSupplierCode(const Conn& conn, const std::string& customerId)
	{
		if (!conn)
			return std::string();

		const auto& ret = conn->template query_s<std::tuple<std::string>>(
		    "SELECT supplierCode FROM supplier_code WHERE customerId = ?", customerId);

		return ret.empty() ? std::string() : std::get<0>(ret[0]);
	}

	template <class Conn> std::string getSupplierCodeOrThrow(const Conn& conn, const std::string& customerId)
	{
		std::string supplierCode = getSupplierCode(conn, customerId);
		if (supplierCode.empty())
		{
			throw std::runtime_error(customerId + " 供应商代码为空!");
		}
		return supplierCode;
	}
};

class SupplierCodeServiceFac
{
public:
	SupplierCodeServiceFac() { IocContainer::RegisterSimple<SupplierCodeService>(); }
};

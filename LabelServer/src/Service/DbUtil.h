#pragma once

#include "connection_pool.hpp"
#include "mysql.hpp"
#include "dbng.hpp"

using namespace ormpp;

/// @brief 从连接池取连接并自动归还的 CRUD 公共骨架。
///
/// 原先每个 Service 的查询方法都手写 4 行样板：取连接 → 判空 → guard → 执行。
/// 这里把前 3 行收为模板函数，调用方只需传 SQL 执行 lambda。
///
/// @tparam R 返回类型（query_s 的模板参数）
/// @param fn  拿到有效连接后执行的查询 lambda，返回 vector<R>
/// @return 连接不可用时返回空 vector；否则返回 lambda 结果
template <typename R> std::vector<R> fetchOrEmpty(std::function<std::vector<R>(std::shared_ptr<dbng<mysql>>)> fn)
{
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)
		return std::vector<R>();

	conn_guard guard(conn);
	return fn(conn);
}

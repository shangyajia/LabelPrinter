#include "OddLotService.h"

#include "connection_pool.hpp"

#include "mysql.hpp"

#pragma execution_character_set("utf-8")

using namespace ormpp;


OddLotServiceFac oddLotServiceFac;


std::vector<OddLot> OddLotService::getOddLot(const OddLotDbConn& conn, const std::string& woId, const std::string& printPkgType)
{
	if (nullptr == conn)  return std::vector<OddLot>();

	// 只取尚未打印的尾数；FOR UPDATE 在调用方事务内锁定这些行，
	// 使"读取尾数 -> 标记已打印"原子化，避免并发生成时重复消费同一批尾数。
	std::string sql = "woId = ? AND printPkgType = ? AND isPrinted = 0 ORDER BY capacity DESC FOR UPDATE";

	return conn->query_s<OddLot>(sql, woId, printPkgType);
}

bool OddLotService::insertOddLot(const OddLotDbConn& conn, const std::vector<OddLot>& oddLots)
{
	if (nullptr == conn)  return false;

	return conn->insert(oddLots) > 0;
}

bool OddLotService::consumeOddLot(const OddLotDbConn& conn, const std::string& woId, const std::string& printPkgType)
{
	if (nullptr == conn)  return false;

	//本版本 ormpp 的 execute() 只接受整条 SQL（无占位符参数绑定），
	//字面量按项目约定用 sqlutil::quote 转义（woId 来自 MES 数据，不能裸拼）
	std::string sql = "UPDATE odd_lot SET isPrinted = 1 WHERE woId = "
		+ sqlutil::quote(woId)
		+ " AND printPkgType = " + sqlutil::quote(printPkgType)
		+ " AND isPrinted = 0";

	return conn->execute(sql);
}
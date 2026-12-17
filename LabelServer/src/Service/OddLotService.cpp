#include "OddLotService.h"

#include "connection_pool.hpp"

#include "mysql.hpp"

#pragma execution_character_set("utf-8")

using namespace ormpp;

OddLotServiceFac oddLotServiceFac;

std::vector<OddLot> OddLotService::getOddLot(const OddLotDbConn& conn, const std::string& woId,
                                             const std::string& printPkgType)
{
	if (nullptr == conn)
		return std::vector<OddLot>();

	// 只取尚未打印的尾数；FOR UPDATE 在调用方事务内锁定这些行，
	// 使"读取尾数 -> 标记已打印"原子化，避免并发生成时重复消费同一批尾数。
	std::string sql = "woId = ? AND printPkgType = ? AND isPrinted = 0 ORDER BY capacity DESC FOR UPDATE";

	return conn->query_s<OddLot>(sql, woId, printPkgType);
}

bool OddLotService::insertOddLot(const OddLotDbConn& conn, const std::vector<OddLot>& oddLots)
{
	if (nullptr == conn)
		return false;

	return conn->insert(oddLots) > 0;
}

bool OddLotService::consumeOddLot(const OddLotDbConn& conn, const std::string& woId, const std::string& printPkgType)
{
	if (nullptr == conn)
		return false;

	// ormpp 的 execute() 不支持参数绑定，WHERE 只能手工拼接。
	// woId/printPkgType 来自 MES 数据，先用 isPlainIdentifier 校验：
	// 含引号/反斜杠等危险字符的值直接拒绝，从根本上杜绝 SQL 注入。
	if (!sqlutil::isPlainIdentifier(woId) || !sqlutil::isPlainIdentifier(printPkgType))
		throw std::runtime_error("consumeOddLot: 非法标识字符（疑似注入）, woId=" + woId);

	std::string sql = "UPDATE odd_lot SET isPrinted = 1 WHERE woId = '" + woId + "' AND printPkgType = '" +
	                  printPkgType + "' AND isPrinted = 0";

	return conn->execute(sql);
}

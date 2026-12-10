#include "MESTrxService.h"

#pragma execution_character_set("utf-8")

bool MESTrxService::insMESTrx(const MESTrx& trx)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return false;

	return conn->insert(trx) > 0;
}

std::vector<MESTrx> MESTrxService::getMESTrx(const std::string& woId, const std::string& customerCode, const std::string& pol, const std::string& packageType)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<MESTrx>();
	return conn->query_s<MESTrx>("where woId = ? and customerCode = ? and pol = ? and packageType = ? and rxType = 0 order by trxDateTime desc", woId, customerCode, pol, packageType);
}

MESTrx MESTrxService::getMESTrxById(int  id)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return MESTrx();
	const auto& ret = conn->query_s<MESTrx>("where id = ?", id);
	if (ret.empty()) return MESTrx();
	return ret.front();
}
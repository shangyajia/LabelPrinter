#include "LabelPrintRecordService.h"

#pragma execution_character_set("utf-8")

bool LabelPrintRecordService::insPrintRecord(const LabelPrintRecord& trx)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return false;

	return conn->insert(trx) > 0;
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecord(const std::string& woId)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<LabelPrintRecord_t>();
	return conn->query_s<LabelPrintRecord_t>("where woID = ? order by recordTime desc", woId);
}

LabelPrintRecord_t LabelPrintRecordService::getPrintRecordId(int  id)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return LabelPrintRecord_t();
	const auto& ret = conn->query_s<LabelPrintRecord_t>("id = ?", id);
	if (ret.empty()) return LabelPrintRecord_t();
	return ret.front();
}


std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecordByTrxGuid(const std::string& trxGuid)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<LabelPrintRecord_t>();
	return conn->query_s<LabelPrintRecord_t>("where trxGuid = ? order by recordTime,id", trxGuid);
}
#include "LabelPrintRecordService.h"
#include "DbUtil.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

LabelPrintRecordServiceFac labelPrintRecordServiceFac;

bool LabelPrintRecordService::insPrintRecord(const LabelPrintRecord& trx)
{
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)
		return false;

	return conn->insert(trx) > 0;
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecord(const std::string& woId)
{
	return fetchOrEmpty<LabelPrintRecord_t>([&](std::shared_ptr<dbng<mysql>> conn) {
		return conn->query_s<LabelPrintRecord_t>(" where woID = ? order by recordTime desc", woId);
	});
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecordId(int id)
{
	return fetchOrEmpty<LabelPrintRecord_t>(
	    [&](std::shared_ptr<dbng<mysql>> conn) { return conn->query_s<LabelPrintRecord_t>("id = ?", id); });
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecordByTrxGuid(const std::string& trxGuid)
{
	return fetchOrEmpty<LabelPrintRecord_t>([&](std::shared_ptr<dbng<mysql>> conn) {
		return conn->query_s<LabelPrintRecord_t>(" where trxGuid = ? order by recordTime,id", trxGuid);
	});
}
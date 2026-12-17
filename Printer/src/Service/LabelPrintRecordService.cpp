#include "LabelPrintRecordService.h"
#include "HttpService.h"

#pragma execution_character_set("utf-8")

bool LabelPrintRecordService::insPrintRecord(const LabelPrintRecord& record)
{
	QString err;
	HttpService http;
	return http.savePrintRecord(record, err);
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecord(const QString& woId)
{
	QString err;
	HttpService http;
	QByteArray byteArr = http.getPrintRecord(woId, err);
	return _fillRecord(byteArr, err);
}

LabelPrintRecord_t LabelPrintRecordService::getPrintRecordId(int id)
{

	QString err;
	HttpService http;
	QByteArray byteArr = http.getPrintRecordById(id, err);
	const auto& vec = _fillRecord(byteArr, err);
	if (vec.empty())
		return LabelPrintRecord_t();

	return vec.front();
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::getPrintRecordByTrxGuid(const QString& trxGuid)
{
	QString err;
	HttpService http;
	QByteArray byteArr = http.getPrintRecordByTrxGuid(trxGuid, err);
	return _fillRecord(byteArr, err);
}

std::vector<LabelPrintRecord_t> LabelPrintRecordService::_fillRecord(const QByteArray& byteArr, QString& err)
{

	std::vector<LabelPrintRecord_t> result;
	if (byteArr.isEmpty())
		return result;

	const QJsonArray jsonArr = HttpServiceHelper::parse(byteArr, err);

	for (const QJsonValue& value : jsonArr)
	{
		const QJsonObject obj = value.toObject();
		LabelPrintRecord_t record;
		record.customerCode = obj.value("customerCode").toString();
		record.label = obj.value("label").toString();
		record.labelType = obj.value("labelType").toString();
		record.lineId = obj.value("lineId").toString();
		record.pol = obj.value("pol").toString();
		record.recordTime = obj.value("recordTime").toString();
		record.trxGuid = obj.value("trxGuid").toString();
		record.woID = obj.value("woID").toString();
		record.id = obj.value("id").toInt();
		result.push_back(record);
	}
	return result;
}
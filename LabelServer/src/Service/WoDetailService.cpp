#include "WoDetailService.h"


#include "WebService/WebService.hpp"
#include "WebService/MesResponse.hpp"
#include "Config/WSConfig.h"

#include "iguana/json_writer.hpp"
#include "iguana/json_reader.hpp"

#pragma execution_character_set("utf-8")

WoDetailServiceFac woDetailServiceFac;


MESWoInfo WoDetailService::getWodetail(const std::string& woId, std::string& errMsg)
{
	QString err;

	MESWoInfo woInfo;

	QByteArray byteArr;
	{
		// 借用池内实例；租约只覆盖 MES 调用本身，解析阶段不再占用实例
		auto lease = WebServicePool::acquire();
		if (!lease)
		{
			errMsg = "查询MES错误:MES 服务繁忙(等待空闲连接超时)";
			return woInfo;
		}
		byteArr = lease->requestWoInfo(WSConfig::WODETAIL_URL, WSConfig::WODETAIL_BODY, woId, err);
	}
	if (!err.isEmpty())
	{
		errMsg = "查询MES错误:" + err.toStdString();
		return woInfo;
	}
	
	_getMESWoInfo(byteArr, woInfo, errMsg);
	return woInfo;
}


bool WoDetailService::_getMESWoInfo(const QByteArray& byteArr, MESWoInfo& mesWoInfo, std::string& err)
{
	QString resData = WebService::analysisResponseXml(byteArr, WSConfig::WODETAIL_RES_TAG);

	//先用 Qt 解析整包响应：MES 失败时返回 "Data":null，iguana 解析 null 会抛异常，
	//导致 Type/Message 中的业务错误信息（如"查無此工單。"）丢失。
	MesResponse resp = parseMesResponse(resData);
	if (!resp.ok)
	{
		err = "MES 响应解析失败:" + resp.error;
		return false;
	}

	//业务失败：返回 MES 的原始描述，而不是 JSON 解析异常信息
	if (0 != resp.type)
	{
		err = resp.message.empty()
			? ("查询MES失败,Type=" + std::to_string(resp.type))
			: resp.message;
		return false;
	}

	if (!resp.hasData)
	{
		err = "MES 返回数据为空";
		return false;
	}

	try
	{
		iguana::from_json(mesWoInfo, toCompactJsonNoNull(resp.data));
	}
	catch (const std::exception& e)
	{
		err = std::string("工单数据解析失败:") + e.what();
		return false;
	}

	return true;
}
#include "OpenWoPOService.h"

#include "Config/WSConfig.h"
#include "../IOC/IOC.hpp"

#include "WebService/WebService.hpp"
#include "WebService/MesResponse.hpp"

#include "iguana/json_writer.hpp"
#include "iguana/json_reader.hpp"

#pragma execution_character_set("utf-8")

OpenWoPOServiceFac openWoPOServiceFac;

std::vector<std::string> OpenWoPOService::getWoPO(const std::string& oriLineId, std::string& err)
{
	QString errMsg;
	QByteArray byteArr;
	{
		// 借用池内实例；租约只覆盖 MES 调用本身，解析阶段不再占用实例
		auto lease = WebServicePool::acquire();
		if (!lease)
		{
			err = "MES 服务繁忙(等待空闲连接超时)";
			return std::vector<std::string>();
		}
		byteArr = lease->requestOpenWoPO(WSConfig::OPEN_WO_PO_URL, WSConfig::OPEN_WO_PO_BODY, oriLineId, errMsg);
	}

	if (!errMsg.isEmpty())
	{
		err = errMsg.toStdString();
		return std::vector<std::string>();
	}
	QString resData = WebService::analysisResponseXml(byteArr, WSConfig::OPEN_WO_PO_RES_TAG);

	//说明：不再用 replace("null","") 兜底——它会把字符串值里合法的 "null" 一起改写。
	//改为剔除 null 键后再交给 iguana（字段缺失时 iguana 保持默认值）。
	MesResponse resp = parseMesResponse(resData);
	if (!resp.ok)
	{
		err = std::string("上游响应 JSON 解析失败:") + resp.error;
		return std::vector<std::string>();
	}
	// 与 WoDetailService 保持一致：Type 非 0 即业务失败，即使带 Data 也不继续解析，
	// 避免把失败响应里的残留数据当成正常结果返回。
	if (0 != resp.type)
	{
		err = resp.message.empty()
			? ("查询PO失败,Type=" + std::to_string(resp.type))
			: resp.message;
		return std::vector<std::string>();
	}
	if (!resp.hasData)
		return std::vector<std::string>();

	std::vector<std::string> poList;
	try
	{
		//Data 节点是 PO 数组，直接反序列化，无需再套一层响应外壳
		iguana::from_json(poList, toCompactJsonNoNull(resp.data));
	}
	catch (const std::exception& e)
	{
		err = std::string("上游响应 JSON 解析失败:") + e.what();
		return std::vector<std::string>();
	}

	return poList;
}
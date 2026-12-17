#pragma once

#include <stdexcept>
#include <string>

#include <QString>
#include "Config.h"

/// MES SOAP 接口配置：三个接口共用同一个服务地址 MES_WS_URL。
/// 环境变量 MES_WS_URL 支持 host:port 形式，也兼容带 http(s):// 的写法；
/// 代码自动拼接协议、/WebService_ShipCustomerLabel.asmx 及各接口的 ?op= 查询串。
/// SOAP 报文模板不含敏感信息，保留在源码中。
struct WSConfig
{
	inline static QString MES_WS_URL = QString::fromStdString(ConfigEnv::getOr("MES_WS_URL", ""));

	inline static const QString WODETAIL_BODY =
	    R"(<soap12:Envelope xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:soap12="http://www.w3.org/2003/05/soap-envelope">
  <soap12:Body>
    <GetWoDetailByWoId xmlns="http://tempuri.org/">
      <Input>%1</Input>
    </GetWoDetailByWoId>
  </soap12:Body>
</soap12:Envelope>)";

	inline static const QString WODETAIL_RES_TAG = "GetWoDetailByWoIdResult";

	inline static const QString OPEN_WO_PO_BODY =
	    R"(<soap12:Envelope xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:soap12="http://www.w3.org/2003/05/soap-envelope">
  <soap12:Body>
    <GetOpenWoPoListByOriLine xmlns="http://tempuri.org/">
      <Input>%1</Input>
    </GetOpenWoPoListByOriLine>
  </soap12:Body>
</soap12:Envelope>)";

	inline static const QString OPEN_WO_PO_RES_TAG = "GetOpenWoPoListByOriLineResult";

	inline static const QString OPEN_WO_LIST_BODY =
	    R"(<soap12:Envelope xmlns:xsi="http://www.w3.org/2001/XMLSchema-instance" xmlns:xsd="http://www.w3.org/2001/XMLSchema" xmlns:soap12="http://www.w3.org/2003/05/soap-envelope">
  <soap12:Body>
    <GetOpenWoListByOriLine xmlns="http://tempuri.org/">
      <Input>%1</Input>
    </GetOpenWoListByOriLine>
  </soap12:Body>
</soap12:Envelope>)";

	inline static const QString OPEN_WO_LIST_RES_TAG = "GetOpenWoListByOriLineResult";

	/// 由 MES_WS_URL 生成完整的 MES 服务地址（含协议与 asmx 路径，不含 ?op=）。
	static QString serviceUrl()
	{
		QString base = MES_WS_URL.trimmed();
		while (base.endsWith('/'))
			base.chop(1);
		if (!base.startsWith("http://") && !base.startsWith("https://"))
			base = "http://" + base;
		if (!base.endsWith("/WebService_ShipCustomerLabel.asmx", Qt::CaseInsensitive))
			base += "/WebService_ShipCustomerLabel.asmx";
		return base;
	}

	static QString woDetailUrl() { return serviceUrl() + "?op=GetWoDetailByWoId"; }

	static QString openWoPoUrl() { return serviceUrl() + "?op=GetOpenWoPoListByOriLine"; }

	static QString openWoListUrl() { return serviceUrl() + "?op=GetOpenWoListByOriLine"; }

	/// @brief 启动校验：缺失 MES 服务地址时拒绝启动（错误信息不输出具体地址）。
	static void validate()
	{
		if (MES_WS_URL.trimmed().isEmpty())
			throw std::runtime_error("配置缺失: MES_WS_URL（格式: host:port）");
	}
};

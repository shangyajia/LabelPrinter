#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/OpenWoListService.h"

#pragma execution_character_set("utf-8")


//查询未结案工单
class OpenWoListController :public ResponseTemplate
{
public:
	OpenWoListController()
	{
		AppData::server().set_http_handler<GET>(
			"/openWoList",
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doGet(req, resp); });
					});
			});

		AppData::server().set_http_handler<OPTIONS>(
			"/openWoList",
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doOptions(req, resp); });
					});
			});
	}

protected:
	void doGet(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		std::string_view oriLineId = req.get_query_value("OriLineId");
		std::string_view customerPo = req.get_query_value("CustomerPo");
		if (oriLineId.empty() || customerPo.empty())
		{
			ResponseData<std::string> data = { -1, "", "传入参数错误" };
			response(req, resp, data);
			return;
		}

		std::string err;
		auto srv = IocContainer::Obj<OpenWoListService>();
		const auto& ret = srv->getWoList(std::string(oriLineId), std::string(customerPo), err);
		if (!err.empty())
		{
			ResponseData<std::string> data = { -2, "", err };
			response(req, resp, data);
		}
		else
		{
			ResponseData<std::vector<OpenWoInfo>> data = { 0, ret, "OK" };
			response(req, resp, data);
		}
	}

	void doOptions(coro_http_request& req, coro_http_response& resp)
	{
		setContent(resp, status_type::ok, "", req.get_header_value("Accept-Encoding"));
		resp.add_header("Access-Control-Max-Age", "600");
	}

};

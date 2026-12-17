#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/OpenWoPOService.h"

#pragma execution_character_set("utf-8")

class OpenWoPOController : public ResponseTemplate
{
public:
	OpenWoPOController()
	{
		AppData::server().set_http_handler<GET>(
		    "/openWoPO", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post(
			        [&]() { safeHandle("OpenWoPOController::doGet", req, resp, [&]() { doGet(req, resp); }); });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/openWoPO", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("OpenWoPOController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doGet(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		std::string_view oriLineId = req.get_query_value("OriLineId");
		if (oriLineId.empty())
		{
			ResponseData<std::string> data = {-1, "", kMsgInvalidParams};
			response(req, resp, data);
			return;
		}

		std::string err;
		auto srv = IocContainer::Obj<OpenWoPOService>();
		const auto ret = srv->getWoPO(std::string(oriLineId), err);
		if (!err.empty())
		{
			ResponseData<std::string> data = {-2, "", err};
			response(req, resp, data);
		}
		else
		{
			ResponseData<std::vector<std::string>> data = {0, ret, "OK"};
			response(req, resp, data);
		}
	}
};

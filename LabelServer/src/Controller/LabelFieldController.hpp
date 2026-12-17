#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/LabelFieldService.h"

#pragma execution_character_set("utf-8")

class LabelFieldController : public ResponseTemplate
{
public:
	LabelFieldController()
	{
		AppData::server().set_http_handler<GET>(
		    "/labelField", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post(
			        [&]() { safeHandle("LabelFieldController::doGet", req, resp, [&]() { doGet(req, resp); }); });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/labelField", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFieldController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doGet(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		auto srv = IocContainer::Obj<LabelFieldService>();
		const auto ret = srv->getLabelField();
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}
};

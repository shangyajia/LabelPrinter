#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/PkgTypeService.h"

#pragma execution_character_set("utf-8")

class PkgTypeController : public ResponseTemplate
{
public:
	PkgTypeController()
	{
		AppData::server().set_http_handler<GET>(
		    "/pkgType", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post(
			        [&]() { safeHandle("PkgTypeController::doGet", req, resp, [&]() { doGet(req, resp); }); });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/pkgType", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("PkgTypeController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doGet(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		auto srv = IocContainer::Obj<PkgTypeService>();
		const auto ret = srv->getPkgType();
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}
};

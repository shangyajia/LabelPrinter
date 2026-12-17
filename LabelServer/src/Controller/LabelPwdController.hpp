#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/LabelPwdService.h"

#pragma execution_character_set("utf-8")

class LabelPwdController : public ResponseTemplate
{
public:
	LabelPwdController()
	{
		AppData::server().set_http_handler<POST>(
		    "/userPwd", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post(
			        [&]() { safeHandle("LabelPwdController::doPost", req, resp, [&]() { doPost(req, resp); }); });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/userPwd", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPwdController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doPost(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		// 支持 GET query 与 POST form-urlencoded；统一做 URL 解码（含 + 与百分号编码）
		const std::string userId = req.get_decode_query_value("userId");
		const std::string pwd = req.get_decode_query_value("pwd");
		if (userId.empty() || pwd.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelPwdService>();
		const auto ret = srv->getUserPwd(userId, pwd);
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}
};

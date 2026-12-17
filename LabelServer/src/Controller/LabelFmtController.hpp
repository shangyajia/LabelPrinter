#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/LabelFmtService.h"

#include "iguana/json_reader.hpp"

#pragma execution_character_set("utf-8")

class LabelFmtController : public ResponseTemplate
{
public:
	LabelFmtController()
	{
		AppData::server().set_http_handler<GET>(
		    "/labelFmt", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFmtController::doGetLabelFmt", req, resp, [&]() { doGetLabelFmt(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<GET>(
		    "/labelFmtCustomerPOL",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFmtController::doGetLabelFmtCustomerPOL", req, resp,
				               [&]() { doGetLabelFmtCustomerPOL(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<POST>(
		    "/insLabelFmt", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post(
			        [&]() { safeHandle("LabelFmtController::doPost", req, resp, [&]() { doPost(req, resp); }); });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/labelFmt", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFmtController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/labelFmtCustomerPOL",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFmtController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/insLabelFmt", [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelFmtController::handleOptions", req, resp, [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doGetLabelFmt(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		// 查询参数可能包含中文（如 labelTyp=硬Tray），HTTP 传输时会进行百分号编码，需解码后再查库
		std::string customerCode = req.get_decode_query_value("customerCode");
		std::string pol = req.get_decode_query_value("pol");
		std::string labelTyp = req.get_decode_query_value("labelTyp");
		if (labelTyp.empty())
			labelTyp = req.get_decode_query_value("labelType");
		if (customerCode.empty() || pol.empty() || labelTyp.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelFmtService>();
		const auto ret = srv->loadLabelFmt(customerCode, pol, labelTyp);
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}

	void doGetLabelFmtCustomerPOL(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		auto srv = IocContainer::Obj<LabelFmtService>();
		const auto ret = srv->getAllCustomerPOL();
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}

	void doPost(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		std::string body(req.get_body());
		if (body.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		LabelFmt fmt;
		if (body.front() == '{')
		{
			try
			{
				iguana::from_json(fmt, body);
			}
			catch (const std::exception&)
			{
				responseFail(req, resp, -1, kMsgInvalidParams);
				return;
			}
		}
		else
		{
			// 客户端以 application/x-www-form-urlencoded 提交，cinatra 已把 body 解析进 query
			fmt.customerCode = req.get_decode_query_value("customerCode");
			fmt.pol = req.get_decode_query_value("pol");
			fmt.labelType = req.get_decode_query_value("labelType");
			fmt.fmt = req.get_decode_query_value("fmt");
			fmt.lastModifyUser = req.get_decode_query_value("lastModifyUser");
			fmt.lastModifyTime = req.get_decode_query_value("lastModifyTime");
		}

		if (fmt.customerCode.empty() || fmt.pol.empty() || fmt.labelType.empty() || fmt.fmt.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}
		if (fmt.lastModifyTime.empty())
			fmt.lastModifyTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toStdString();

		auto srv = IocContainer::Obj<LabelFmtService>();
		bool bRet = srv->saveLabelFmt(fmt);

		ResponseData<std::string> data = {bRet ? 0 : -1, "", bRet ? "OK" : "保存模板失败"};
		response(req, resp, data);
	}
};

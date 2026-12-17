#pragma once

#include <string>
#include <string_view>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/LabelPrintRecordService.h"

#include "iguana/json_reader.hpp"

#pragma execution_character_set("utf-8")

class LabelPrintRecordController : public ResponseTemplate
{
public:
	LabelPrintRecordController()
	{
		AppData::server().set_http_handler<GET>(
		    "/labelPrintRecordByWoId",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::doGetRecordByWoId", req, resp,
				               [&]() { doGetRecordByWoId(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<GET>(
		    "/labelPrintRecordById",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::doGetRecordById", req, resp,
				               [&]() { doGetRecordById(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<GET>(
		    "/getPrintRecordByTrxGuid",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::doGetRecordByTrxGuid", req, resp,
				               [&]() { doGetRecordByTrxGuid(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<POST>(
		    "/insPrintRecord",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::doPost", req, resp, [&]() { doPost(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/labelPrintRecordByWoId",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::handleOptions", req, resp,
				               [&]() { handleOptions(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/labelPrintRecordById",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::handleOptions", req, resp,
				               [&]() { handleOptions(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/getPrintRecordByTrxGuid",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::handleOptions", req, resp,
				               [&]() { handleOptions(req, resp); });
			    });
		    });

		AppData::server().set_http_handler<OPTIONS>(
		    "/insPrintRecord",
		    [this](coro_http_request& req, coro_http_response& resp) -> async_simple::coro::Lazy<void> {
			    co_await coro_io::post([&]() {
				    safeHandle("LabelPrintRecordController::handleOptions", req, resp,
				               [&]() { handleOptions(req, resp); });
			    });
		    });
	}

protected:
	void doGetRecordByWoId(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		std::string woId(req.get_query_value("woId"));
		if (woId.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelPrintRecordService>();
		const auto ret = srv->getPrintRecord(woId);
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}

	void doGetRecordById(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		std::string id(req.get_query_value("id"));
		if (id.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelPrintRecordService>();
		const auto ret = srv->getPrintRecordId(atoi(id.c_str()));
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}

	void doGetRecordByTrxGuid(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		std::string trxGuid(req.get_query_value("trxGuid"));
		if (trxGuid.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelPrintRecordService>();
		const auto ret = srv->getPrintRecordByTrxGuid(trxGuid);
		ResponseData<decltype(ret)> data = {0, ret, "OK"};
		response(req, resp, data);
	}

	void doPost(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp))
			return;

		LabelPrintRecord labelRecord;
		std::string body(req.get_body());
		if (body.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		if (body.front() == '{')
		{
			try
			{
				iguana::from_json(labelRecord, body);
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
			labelRecord.customerCode = req.get_decode_query_value("customerCode");
			labelRecord.label = req.get_decode_query_value("label");
			labelRecord.labelType = req.get_decode_query_value("labelType");
			labelRecord.lineId = req.get_decode_query_value("lineId");
			labelRecord.pol = req.get_decode_query_value("pol");
			labelRecord.trxGuid = req.get_decode_query_value("trxGuid");
			labelRecord.woID = req.get_decode_query_value("woID");
		}

		if (labelRecord.woID.empty() || labelRecord.label.empty())
		{
			responseFail(req, resp, -1, kMsgInvalidParams);
			return;
		}

		auto srv = IocContainer::Obj<LabelPrintRecordService>();
		bool bRet = srv->insPrintRecord(labelRecord);

		ResponseData<std::string> data = {bRet ? 0 : -1, "", bRet ? "OK" : "插入打印记录失败"};
		response(req, resp, data);
	}
};

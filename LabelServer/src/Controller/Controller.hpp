#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include <charconv>
#include <cstdint>

#include "iguana/json_reader.hpp"
#include "IOC/IOC.hpp"
#include "ResponseTemplate.h"
#include "Struct/ResponseData.h"

using namespace cinatra;

/// 通用 CRUD 模板，暂未使用（各接口均为专用逻辑），保留作扩展骨架。
template<typename E, typename S>
class Controller:public ResponseTemplate
{
public:
	Controller(const std::string& uri)
	{
		AppData::server().set_http_handler<GET>(
			uri,
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doGet(req, resp); });
					});
			});

		AppData::server().set_http_handler<POST>(
			uri,
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doPost(req, resp); });
					});
			});

		AppData::server().set_http_handler<PUT>(
			uri,
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doPut(req, resp); });
					});
			});

		AppData::server().set_http_handler<DEL>(
			uri,
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doDelete(req, resp); });
					});
			});
		AppData::server().set_http_handler<OPTIONS>(
			uri,
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doOptions(req, resp); });
					});
			});
	}

protected:

	virtual void doGet(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		std::unordered_map<std::string, std::string> queries;
		for (auto& [key, val] : req.get_queries())
		{
			queries[std::string(key)] = req.get_decode_query_value(key);
		}
		std::string err;
		auto srv = IocContainer::Obj<S>();
		std::vector<E> entities = queries.empty() ? srv->getEntity(&err) : srv->getEntityByCondition(queries, &err);

		if (!err.empty())
		{
			ResponseData<std::string> data = { -1, "", err };
			response(req, resp, data);
			return;
		}

		ResponseData<std::vector<E>> data = { 0, entities, "" };
		response(req, resp, data);
	}

	virtual void doPost(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		// get_body() 不保证 NUL 结尾，用 (data,size) 构造避免越界读
		std::string req_body(req.get_body().data(), req.get_body().size());

		std::string errMsg;
		try
		{
			if (req_body.starts_with("[{"))
			{
				std::vector<E> entities;
				iguana::from_json(entities, req_body);
				const bool bRet = IocContainer::Obj<S>()->insertEntity(entities, &errMsg);
				ResponseData<std::string> data = { bRet ? 0 : -1, "", errMsg };
				response(req, resp, data);
			}
			else
			{
				E entity;
				if (!req_body.empty()) iguana::from_json(entity, req_body);
				const bool bRet = IocContainer::Obj<S>()->insertEntity(entity, &errMsg);
				ResponseData<E> data = { bRet ? 0 : -1, entity, errMsg };
				response(req, resp, data);
			}
		}
		catch (const std::exception& e)
		{
			const std::string msg = std::string("请求体 JSON 解析失败:") + e.what();
			ResponseData<std::string> data = { -1, "", msg };
			response(req, resp, data);
		}
	}

	virtual void doPut(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		std::string req_body(req.get_body().data(), req.get_body().size());
		E entity;

		try
		{
			if (!req_body.empty())
			{
				iguana::from_json(entity, req_body);
			}
		}
		catch (const std::exception& e)
		{
			const std::string msg = std::string("请求体 JSON 解析失败:") + e.what();
			ResponseData<std::string> data = { -1, "", msg };
			response(req, resp, data);
			return;
		}

		std::string err;
		const bool bRet = IocContainer::Obj<S>()->updateEntity(entity, &err);
		ResponseData<E> data = { bRet ? 0 : -1, entity, err };
		response(req, resp, data);
	}

	virtual void doDelete(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		// from_chars 完整消费校验，避免非法 id 静默变 0 删错记录
		const std::string strId = req.get_decode_query_value("id");
		std::int64_t id = 0;
		const char* first = strId.data();
		const char* last = first + strId.size();
		const auto [end, ec] = std::from_chars(first, last, id);
		if (ec != std::errc{} || end != last || id <= 0)
		{
			ResponseData<std::string> data = { -1, "", "id 参数错误" };
			response(req, resp, data);
			return;
		}

		std::string err;
		const bool bRet = IocContainer::Obj<S>()->deleteEntityById(id, &err);
		ResponseData<std::int64_t> data = { (bRet && err.empty()) ? 0 : -1, id, err };
		response(req, resp, data);
	}

	virtual void doOptions(coro_http_request& req, coro_http_response& resp)
	{
		// 预检不鉴权，其余响应头与其它路径一致
		setContent(resp, status_type::ok, "", req.get_header_value("Accept-Encoding"));
		resp.add_header("Access-Control-Max-Age", "600");
	}
};

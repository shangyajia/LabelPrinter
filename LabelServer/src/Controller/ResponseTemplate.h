#pragma once
#include <string>
#include <string_view>
#include <exception>
#include <utility>
#include <cstddef>

#include "AppData/AppData.h"
#include "Config/Config.h"
#include "Log.hpp"
#include "iguana/json_writer.hpp"

using namespace cinatra;

#pragma execution_character_set("utf-8")

/// 所有 Controller 的公共基类：统一鉴权、CORS、成功响应与异常兜底。
/// 所有路径一律经 setContent 写出，异常也返回带错误信息的 JSON（避免空 501）。
class ResponseTemplate
{
public:
	/// 指定 origin 回显具体域并允许凭证；否则用 *（不与 Allow-Credentials 并存）。
	static void applyCors(coro_http_response& resp)
	{
		if (Config::corsOrigin.empty())
		{
			resp.add_header("Access-Control-Allow-Origin", "*");
			resp.add_header("Access-Control-Allow-Headers", "*");
		}
		else
		{
			resp.add_header("Access-Control-Allow-Origin", Config::corsOrigin);
			resp.add_header("Access-Control-Allow-Headers", "Content-Type, Authorization");
			resp.add_header("Access-Control-Allow-Credentials", "true");
			resp.add_header("Vary", "Origin");
		}
		resp.add_header("Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS");
	}

	/// 所有响应的唯一出口，保证 Content-Type / no-store / CORS / 压缩编码一致。
	/// acceptEncoding 用于 auto 模式协商。
	static void setContent(coro_http_response& resp, status_type status,
		std::string body, std::string_view acceptEncoding)
	{
		resp.add_header("Content-Type", "application/json");
		// /genLabel 等接口有写副作用，禁止任何中间层缓存或预取
		resp.add_header("Cache-Control", "no-store");
		applyCors(resp);

		// always(默认)=无条件 gzip；auto=按 Accept-Encoding 协商（未命中传 none 才是明文）；off=明文。
		bool useGzip = false;
		if (Config::gzipMode == "always")
			useGzip = true;
		else if (Config::gzipMode == "auto")
			useGzip = acceptEncoding.find("gzip") != std::string_view::npos;

		resp.set_status_and_content(status, std::move(body),
			useGzip ? content_encoding::gzip : content_encoding::none);
	}

	/// 可选鉴权，token 为空时不启用。生产优先 Authorization: Bearer，?token= 仅为兼容老客户端。
	virtual bool preprocess(coro_http_request& req, coro_http_response& resp)
	{
		if (!Config::authToken.empty())
		{
			std::string_view token = req.get_header_value("Authorization");
			constexpr std::string_view bearer = "Bearer ";
			if (token.size() > bearer.size() && token.substr(0, bearer.size()) == bearer)
				token.remove_prefix(bearer.size());
			if (token.empty())
				token = req.get_query_value("token");

			if (!constantTimeEquals(token, std::string_view(Config::authToken)))
			{
				setContent(resp, status_type::unauthorized,
					"{\"type\":-1,\"message\":\"Unauthorized\",\"data\":\"\"}",
					req.get_header_value("Accept-Encoding"));
				return false;
			}
		}
		return true;
	}

	/// @brief 统一的异常兜底。错误细节只写日志，不回显给客户端（避免信息泄露）。
	static void responseException(coro_http_request& req, coro_http_response& resp, const char* what)
	{
		Log::saveLog(QString("HTTP handler exception: %1").arg(QString::fromUtf8(what ? what : "unknown")),
			Log::Level::ERR);
		setContent(resp, status_type::internal_server_error,
			"{\"type\":-1,\"message\":\"Internal Server Error\",\"data\":\"\"}",
			req.get_header_value("Accept-Encoding"));
	}

	static void responseException(coro_http_request& req, coro_http_response& resp, const std::exception& e)
	{
		responseException(req, resp, e.what());
	}

	/// handler 包装器：捕获所有异常并写出 500。每个 set_http_handler 都应经它调用。
	template<typename F>
	static void safeHandle(coro_http_request& req, coro_http_response& resp, F&& fn)
	{
		try
		{
			fn();
		}
		catch (const std::exception& e)
		{
			responseException(req, resp, e);
		}
		catch (...)
		{
			responseException(req, resp, "unknown non-std exception");
		}
	}

	template<typename T>
	void response(coro_http_request& req, coro_http_response& resp, const T& res)
	{
		try
		{
			std::string sData;
			iguana::to_json(res, sData);
			setContent(resp, status_type::ok, std::move(sData),
				req.get_header_value("Accept-Encoding"));
		}
		catch (const std::exception& e)
		{
			responseException(req, resp, e);
		}
	}

	/// 普通重载优先于模板被选中，避免类内显式特化这种非标准写法。
	void response(coro_http_request& req, coro_http_response& resp, const std::string& res)
	{
		try
		{
			setContent(resp, status_type::ok, res, req.get_header_value("Accept-Encoding"));
		}
		catch (const std::exception& e)
		{
			responseException(req, resp, e);
		}
	}

private:
	/// 恒定时间比较，避免令牌逐字节早退造成的时序侧信道。
	static bool constantTimeEquals(std::string_view a, std::string_view b)
	{
		const std::size_t n = a.size() > b.size() ? a.size() : b.size();
		unsigned char diff = 0;
		for (std::size_t i = 0; i < n; ++i)
		{
			const unsigned char ca = i < a.size() ? static_cast<unsigned char>(a[i]) : 0;
			const unsigned char cb = i < b.size() ? static_cast<unsigned char>(b[i]) : 0;
			diff = static_cast<unsigned char>(diff | (ca ^ cb));
		}
		volatile unsigned char sink = diff; // 阻止优化掉累积结果
		return sink == 0 && a.size() == b.size();
	}
};

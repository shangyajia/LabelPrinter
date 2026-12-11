#pragma once

#include <charconv>
#include <string>
#include <string_view>
#include <cstddef>
#include <QByteArray>
#include <QDate>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include "Controller.hpp"
#include "IOC/IOC.hpp"
#include "Service/LabelGenService.h"

#pragma execution_character_set("utf-8")

class LabelGenController :public ResponseTemplate
{
public:
	LabelGenController()
	{
		AppData::server().set_http_handler<POST>(
			"/genLabel",
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { handleGen(req, resp); });
					});
			});

		AppData::server().set_http_handler<OPTIONS>(
			"/genLabel",
			[this](coro_http_request& req, coro_http_response& resp)->async_simple::coro::Lazy<void> {
				co_await coro_io::post([&]() {
					safeHandle(req, resp, [&]() { doOptions(req, resp); });
					});
			});
	}

protected:
	void handleGen(coro_http_request& req, coro_http_response& resp)
	{
		if (!preprocess(req, resp)) return;

		
		std::string userId(req.get_query_value("UserId"));
		std::string woId(req.get_query_value("WoId"));
		std::string pkgType(req.get_query_value("PackageType"));
		std::string batchQty(req.get_query_value("BatchQty"));
		std::string prodDate(req.get_query_value("ProdDate"));

		const std::string_view bodySv = req.get_body();
		if (!bodySv.empty())
		{
			const std::string body(bodySv.data(), bodySv.size());
			parseBodyParams(body, woId, pkgType, batchQty, prodDate);
		}

		if (woId.empty() || pkgType.empty() || batchQty.empty() || prodDate.empty())
		{
			ResponseData<std::string> data = { -1, "", "传入参数错误" };
			response(req, resp, data);
			return;
		}

		// 生产日期必须能解析：否则日期段会静默变成空串，照样入库成功、打出缺字段的错标签
		const QDate prodDateValue = QDate::fromString(QString::fromStdString(prodDate), "yyyy-MM-dd");
		if (!prodDateValue.isValid())
		{
			ResponseData<std::string> data = { -1, "", "ProdDate 必须为 yyyy-MM-dd 格式的合法日期" };
			response(req, resp, data);
			return;
		}

		// 解析并校验 BatchQty：from_chars 完整消费（string_view 不保证 NUL 结尾，禁止 atoi 越界读）
		int qty = 0;
		const char* bFirst = batchQty.data();
		const char* bLast = bFirst + batchQty.size();
		auto [bEnd, bEc] = std::from_chars(bFirst, bLast, qty);
		if (bEc != std::errc{} || bEnd != bLast || qty < 1 || qty > 100000)
		{
			ResponseData<std::string> data = { -1, "", "BatchQty 必须为 1~100000 之间的整数" };
			response(req, resp, data);
			return;
		}

		std::string err;
		std::string labelJson;
		auto srv = IocContainer::Obj<LabelGenService>();
		srv->genLabel(userId,woId, pkgType, qty, prodDate, err, labelJson);

		if (!err.empty())
		{
			ResponseData<std::string> data = { -2, "", err };
			response(req, resp, data);
		}
		else
		{
			// 复用服务层已序列化的标签 JSON，避免对同一数组二次序列化。
			// 手写拼接而非走 ResponseData<std::string> 反射：后者会把 labelJson
			// 当字符串再加一层引号转义，破坏已生成的数组结构。
			std::string respJson = "{\"type\":0,\"message\":\"OK\",\"data\":" + labelJson + "}";
			response(req, resp, respJson);
		}
	}

	void doOptions(coro_http_request& req, coro_http_response& resp)
	{
		setContent(resp, status_type::ok, "", req.get_header_value("Accept-Encoding"));
		// 缩短预检缓存，避免 CORS/鉴权策略变更后浏览器最长缓存一天
		resp.add_header("Access-Control-Max-Age", "600");
	}

private:
	/// percent-decode + '+' -> 空格（form-urlencoded）
	static std::string urlDecode(std::string_view s)
	{
		static const auto hex = [](char c) -> int {
			if (c >= '0' && c <= '9') return c - '0';
			if (c >= 'a' && c <= 'f') return c - 'a' + 10;
			if (c >= 'A' && c <= 'F') return c - 'A' + 10;
			return -1;
		};
		std::string out;
		out.reserve(s.size());
		for (std::size_t i = 0; i < s.size(); ++i)
		{
			if (s[i] == '+') { out += ' '; }
			else if (s[i] == '%' && i + 2 < s.size() && hex(s[i + 1]) >= 0 && hex(s[i + 2]) >= 0)
			{
				out += static_cast<char>(hex(s[i + 1]) * 16 + hex(s[i + 2]));
				i += 2;
			}
			else out += s[i];
		}
		return out;
	}

	/// @brief 从 POST body 解析 WoId/PackageType/BatchQty/ProdDate。
	///        支持 application/x-www-form-urlencoded 与 JSON 对象；限 64KiB 防大包。
	///        只覆盖非空值，未提供的字段保留 query 中的值。
	static void parseBodyParams(const std::string& body,
		std::string& woId, std::string& pkgType, std::string& batchQty, std::string& prodDate)
	{
		if (body.empty() || body.size() > 64 * 1024) return;

		if (body.front() == '{')
		{
			QJsonParseError pe;
			const QJsonDocument doc = QJsonDocument::fromJson(
				QByteArray(body.data(), static_cast<int>(body.size())), &pe);
			if (pe.error != QJsonParseError::NoError || !doc.isObject()) return;

			const QJsonObject obj = doc.object();
			const auto read = [&obj](const char* key) -> std::string {
				const QJsonValue v = obj.value(QString::fromLatin1(key));
				if (v.isString()) return v.toString().toStdString();
				if (v.isDouble()) return std::to_string(static_cast<long long>(v.toDouble()));
				return std::string();
			};
			const std::string a = read("WoId"), b = read("PackageType"), c = read("BatchQty"), d = read("ProdDate");
			if (!a.empty()) woId = a;
			if (!b.empty()) pkgType = b;
			if (!c.empty()) batchQty = c;
			if (!d.empty()) prodDate = d;
			return;
		}

		std::size_t pos = 0;
		while (pos < body.size())
		{
			const std::size_t amp = body.find('&', pos);
			const std::size_t end = (amp == std::string::npos) ? body.size() : amp;
			const std::string_view pair(body.data() + pos, end - pos);
			const std::size_t eq = pair.find('=');
			if (eq != std::string_view::npos)
			{
				const std::string key = urlDecode(pair.substr(0, eq));
				const std::string val = urlDecode(pair.substr(eq + 1));
				if (key == "WoId" && !val.empty()) woId = val;
				else if (key == "PackageType" && !val.empty()) pkgType = val;
				else if (key == "BatchQty" && !val.empty()) batchQty = val;
				// 客户端把 4 个参数一起放在 form body 里，漏掉 ProdDate 会直接报"传入参数错误"
				else if (key == "ProdDate" && !val.empty()) prodDate = val;
			}
			if (amp == std::string::npos) break;
			pos = amp + 1;
		}
	}

};

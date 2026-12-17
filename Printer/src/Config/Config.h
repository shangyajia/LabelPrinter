#pragma once

#include <string>
#include <stdexcept>

#include "../../../Common/Utils/ConfigEnv.h"

/// Printer 运行配置：已取消数据库直连，仅通过 HTTP 调用 LabelServer。
/// 服务端地址支持环境变量 LABEL_SERVER_HOST（兼容旧变量 DB_IP）或 cfg.ini；
/// 鉴权 token 通过环境变量 LABEL_AUTH_TOKEN 注入，源码不保留默认密钥。
struct Config
{
	/// LabelServer 主机地址：优先环境变量 LABEL_SERVER_HOST，其次旧变量 DB_IP，最后 cfg.ini（由 AppInit::loadCfg 填充）
	inline static std::string serverHost = ConfigEnv::getOr("LABEL_SERVER_HOST", ConfigEnv::getOr("DB_IP", ""));

	/// 调用 LabelServer 时的鉴权 token（不带 "Bearer " 前缀）：优先环境变量 LABEL_AUTH_TOKEN，其次 cfg.ini（由
	/// AppInit::loadCfg 填充）。
	inline static std::string authToken = ConfigEnv::getOr("LABEL_AUTH_TOKEN", "");

	/// 是否强制要求鉴权 token：默认 true（缺 token 拒绝启动）。
	/// 开发环境如需关闭鉴权，必须显式设置 LABEL_AUTH_REQUIRED=0。
	inline static bool authRequired = ConfigEnv::getBool("LABEL_AUTH_REQUIRED", true);

	// 标签服务端(LabelServer) HTTP 端口，可用 LABEL_SRV_PORT 或 cfg.ini 的 LABEL_SRV_PORT 覆盖
	inline static int srvPort = ConfigEnv::getInt("LABEL_SRV_PORT", 10000, 1);
	// HTTP 请求超时(ms)，可用 HTTP_TIMEOUT_MS 或 cfg.ini 的 HTTP_TIMEOUT_MS 覆盖；批量生成上百张时 5 秒不够
	inline static int httpTimeoutMs = ConfigEnv::getInt("HTTP_TIMEOUT_MS", 30000, 1);

	/// @brief 启动校验：缺失必需配置时抛异常拒绝启动；错误信息只包含配置项名称，不输出配置值。
	static void validate()
	{
		if (serverHost.empty())
			throw std::runtime_error(
			    "配置缺失: LABEL_SERVER_HOST（请设置环境变量 LABEL_SERVER_HOST，或兼容使用 DB_IP / cfg.ini）");
		if (authRequired && authToken.empty())
			throw std::runtime_error("配置缺失: LABEL_AUTH_TOKEN（请设置环境变量 LABEL_AUTH_TOKEN 或 "
			                         "cfg.ini；开发环境如需关闭鉴权请显式设置 LABEL_AUTH_REQUIRED=0）");
	}
};

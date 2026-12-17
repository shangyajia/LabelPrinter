#pragma once

#if defined(ORMPP_ENABLE_LOG) && defined(NDEBUG)
#error "Release 构建禁止定义 ORMPP_ENABLE_LOG：避免 SQL 与参数写入日志并增加生产开销"
#endif

#include <string>
#include <stdexcept>

#include "../../../Common/Utils/ConfigEnv.h"

/// LabelServer 运行配置：所有敏感项均通过环境变量（LABEL_*）注入，源码不保留默认密钥。
/// 配置缺失时由 Config::validate() 在启动阶段直接拒绝启动。
struct Config
{
	// 静态初始化期即被读取，必须为编译期常量，不可用 getEnvInt 动态初始化。
	inline static int SERVER_PORT = 10000;

	inline static std::string dbIP = ConfigEnv::getOr("DB_IP", "localhost");
	inline static std::string dbUser = ConfigEnv::getOr("DB_USER", "");
	/// 生产环境必须通过 DB_PWD 注入，禁止在源码中保留默认密码。
	inline static std::string dbPwd = ConfigEnv::getOr("DB_PWD", "");
	inline static std::string dbName = ConfigEnv::getOr("DB_NAME", "label");
	inline static int timeout = 100;
	inline static int port = 3306;

	/// 鉴权 token（不带 "Bearer " 前缀），非空即全站生效。客户端用 Authorization: Bearer <token>。
	/// 禁止在源码中保留默认值，生产环境必须通过 LABEL_AUTH_TOKEN 注入。
	inline static std::string authToken = ConfigEnv::getOr("LABEL_AUTH_TOKEN", "");

	/// 是否强制要求鉴权 token：默认 true（缺 token 拒绝启动）。
	/// 开发环境如需关闭鉴权，必须显式设置 LABEL_AUTH_REQUIRED=0（启动时会打印告警）。
	inline static bool authRequired = ConfigEnv::getBool("LABEL_AUTH_REQUIRED", true);

	/// 非空回显具体域并允许凭证；为空用 * 且不带 credentials（"*" 与 credentials 不能并存）。
	inline static std::string corsOrigin = ConfigEnv::getOr("LABEL_CORS_ORIGIN", "");

	/// 是否暴露 /metrics（默认关闭）。该端点不经过 preprocess 鉴权，开启需在网关层限制来源。
	inline static bool enableMetrics = ConfigEnv::getBool("LABEL_METRICS", false);

	/// 响应压缩（LABEL_GZIP）：always=无条件 gzip（默认），auto=按 Accept-Encoding 协商，off=明文。
	/// 所有响应统一走 setContent，编码行为一致。
	inline static std::string gzipMode = ConfigEnv::lowerAscii(ConfigEnv::getOr("LABEL_GZIP", "always"));

	/// MES SOAP 持久实例数（并发上限），默认 8，可用 LABEL_WS_POOL_SIZE 调整(1~32)。
	inline static int wsPoolSize = ConfigEnv::getInt("LABEL_WS_POOL_SIZE", 8, 1);

	/// 池内实例全部占用时，新请求等待空闲实例的上限（毫秒），默认 30000，可用 LABEL_WS_WAIT_MS 调整。
	/// 超时后请求快速失败并返回「MES 繁忙」，避免工作线程被无限挂住。0 表示不等待、立即失败。
	inline static int wsWaitTimeoutMs = ConfigEnv::getInt("LABEL_WS_WAIT_MS", 30000, 0);

	/// @brief 启动校验：缺失必需配置时抛异常拒绝启动；错误信息只包含配置项名称，不输出配置值。
	static void validate()
	{
		if (dbIP.empty())
			throw std::runtime_error("配置缺失: DB_IP");
		if (dbUser.empty())
			throw std::runtime_error("配置缺失: DB_USER");
		if (dbPwd.empty())
			throw std::runtime_error("配置缺失: DB_PWD");
		if (dbName.empty())
			throw std::runtime_error("配置缺失: DB_NAME");
		if (authRequired && authToken.empty())
			throw std::runtime_error(
			    "配置缺失: LABEL_AUTH_TOKEN（开发环境如需关闭鉴权请显式设置 LABEL_AUTH_REQUIRED=0）");
	}
};

#pragma once
#include <thread>
#include <algorithm>

#include "cinatra.hpp"
#include "Config/Config.h"

/// @brief 全局服务实例的访问入口。
///
/// @note 使用函数内静态(Meyers Singleton)：保证首次调用时才构造服务器，
///       消除跨翻译单元的静态初始化顺序依赖；同时自动在进程退出时析构，
///       不再需要手写 new/delete。
struct AppData
{
	/// hardware_concurrency() 在部分环境返回 0，会导致服务器 0 线程、连接池 0 连接。
	static int maxThreadNum()
	{
		static const int n = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));
		return n;
	}

	static cinatra::coro_http_server& server()
	{
		static cinatra::coro_http_server instance(maxThreadNum(), Config::SERVER_PORT);
		return instance;
	}
};

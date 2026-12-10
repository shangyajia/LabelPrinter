#pragma once
#include <thread>
#include <algorithm>

#include "cinatra.hpp"
#include "Config/Config.h"

/// @brief 全局服务实例的访问入口。
///
/// @note 使用函数内静态(Meyers Singleton)而非 inline static 数据成员：
///       保证首次调用时才构造服务器，消除跨翻译单元的静态初始化顺序依赖，
///       同时便于在 main() 末尾显式调用 shutdown() 控制释放时机。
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
		return *instance();
	}

	/// @brief 在 main() 末尾、QCoreApplication 析构之前显式释放 server。
	///        若交给静态析构期，QCoreApplication 已被销毁，时机不如原实现可控。
	static void shutdown()
	{
		cinatra::coro_http_server*& p = instance();
		delete p;
		p = nullptr;
	}

private:
	static cinatra::coro_http_server*& instance()
	{
		static cinatra::coro_http_server* p = new cinatra::coro_http_server(maxThreadNum(), Config::SERVER_PORT);
		return p;
	}
};

#include <QtCore/QCoreApplication>
#include <QString>
#include <iostream>
#include <exception>
#include "AppData/AppData.h"
#include "Config/WSConfig.h"
#include "Controller/RegisterRoutes.h"
#include "Log.hpp"

#include "mysql.hpp"
#include "connection_pool.hpp"
#include "dbng.hpp"
using namespace ormpp;

/// @brief 记录致命错误。日志本身也可能抛（磁盘满/无权限），不能再往外抛
static void logFatal(const std::string& msg)
{
	std::cerr << "FATAL: " << msg << std::endl;

	try
	{
		Log::saveLog(QString::fromStdString("FATAL: " + msg), Log::Level::ERR);
	}
	catch (...)
	{
	}
}

int main(int argc, char* argv[])
{
	try
	{
		const char* VERSION = "1.0.7";

		// Qt 同步网络请求(QEventLoop/QTimer/QNetworkAccessManager)依赖 QCoreApplication
		QCoreApplication app(argc, argv);

		// 启动校验：缺少必需配置（数据库凭据 / 鉴权 token / MES 地址）直接拒绝启动
		Config::validate();
		WSConfig::validate();

		// 初始化DB
		connection_pool<dbng<mysql>>::instance().init(AppData::maxThreadNum(), Config::dbIP.c_str(),
		                                              Config::dbUser.c_str(), Config::dbPwd.c_str(),
		                                              Config::dbName.c_str(), Config::timeout, Config::port);

		std::cout << "App version " << VERSION << std::endl;
		std::cout << "Serve start on " << Config::SERVER_PORT << std::endl;

		// 指标端点默认关闭；开启后该端点由 cinatra 内部注册，不经过 preprocess 鉴权
		AppData::server().use_metrics(Config::enableMetrics);

		// 显式注册路由，避免依赖 Controller 头文件末尾全局对象的静态初始化顺序
		registerHttpRoutes();

		Log::clearLog(7); // 按保留期清理历史日志，保留所有 Error
		Log::saveLog(QString("LabelServer start on port %1, threads=%2, wsPool=%3, wsWaitMs=%4, metrics=%5, gzip=%6")
		                 .arg(Config::SERVER_PORT)
		                 .arg(AppData::maxThreadNum())
		                 .arg(Config::wsPoolSize)
		                 .arg(Config::wsWaitTimeoutMs)
		                 .arg(Config::enableMetrics ? "on" : "off")
		                 .arg(QString::fromStdString(Config::gzipMode)),
		             Log::Level::INFO);

		if (Config::authToken.empty())
			Log::saveLog("WARNING: LABEL_AUTH_TOKEN 未配置且 LABEL_AUTH_REQUIRED=0，全站鉴权已关闭", Log::Level::ERR);

		if (Config::enableMetrics)
			Log::saveLog(
			    "WARNING: /metrics is enabled but NOT protected by LABEL_AUTH_TOKEN; restrict it at the network layer",
			    Log::Level::ERR);

		AppData::server().sync_start();

		Log::saveLog(QString("LabelServer stopped"), Log::Level::INFO);
		// sync_start() 已返回，不会再有请求；server 为函数内静态对象，
		// 返回后随静态析构期自动释放（cinatra 不依赖 Qt 事件循环，析构顺序无影响）
		return 0;
	}
	catch (const std::exception& e)
	{
		// 原来没有 try/catch：数据库连不上时 init() 抛异常直接 std::terminate，
		// 服务"无声退出"，现场只看到一个进程消失
		logFatal(e.what());
		return 1;
	}
	catch (...)
	{
		logFatal("unknown exception");
		return 1;
	}
}

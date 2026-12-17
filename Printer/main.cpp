#include "View/Printer.h"
#include <QtWidgets/QApplication>
#include <QFile>
#include <QMessageBox>
#include <QSharedMemory>

#include "AppInit/AppInit.h"
#include "Utils.hpp"
#include "HttpDownload/AppUpdate.hpp"
#include "Config/Config.h"
#include "AppData/AppData.h"
#include "Log/AppLogger.h"

#include <windows.h>
#include <DbgHelp.h>

#pragma comment(lib, "dbghelp.lib")

#pragma execution_character_set("utf-8")

static LONG WINAPI AppExceptionCallback(struct _EXCEPTION_POINTERS* ExceptionInfo)
{
	// 获取应用程序目录路径
	QString logFile = QApplication::applicationDirPath() + "/log";

	// 如果目录不存在，则创建
	if (!QDir(logFile).exists())
	{
		QDir().mkdir(logFile);
	}

	// 生成唯一的Dump文件名
	QString dumpName =
	    QString("%1/%2.dmp").arg(logFile).arg(QDateTime::currentDateTime().toString("yyyy_MM_dd_hh_mm_ss"));

	// 创建Dump文件
	HANDLE hDumpFile = CreateFileW(dumpName.toStdWString().c_str(), GENERIC_READ | GENERIC_WRITE,
	                               FILE_SHARE_WRITE | FILE_SHARE_READ, 0, CREATE_ALWAYS, 0, 0);
	if (hDumpFile != INVALID_HANDLE_VALUE)
	{
		MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
		dumpInfo.ThreadId = GetCurrentThreadId();
		dumpInfo.ExceptionPointers = ExceptionInfo;
		dumpInfo.ClientPointers = TRUE;

		// 使用DbgHelp库生成Dump文件
		MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), hDumpFile, MiniDumpWithDataSegs,
		                  ExceptionInfo ? &dumpInfo : nullptr, nullptr, nullptr);

		// 关闭文件句柄
		CloseHandle(hDumpFile);
	}

	// 显示错误对话框并退出程序
	QMessageBox::critical(nullptr, QString("Application Error"), QString("Application has crashed!"), QMessageBox::Ok);

	// 返回EXCEPTION_EXECUTE_HANDLER，表示异常已被处理
	return EXCEPTION_EXECUTE_HANDLER;
}

static int updateApp()
{
	QFile file(Utils::resourcePath("Printer.exe") + ".old");
	file.remove();

	AppUpdate appUpdate;
	QUrl url(QString("http://%1/SoftWare/Printer/versions.ini").arg(QString::fromUtf8(Config::serverHost.c_str())));
	int bNeedUpdate = appUpdate.checkVer(AppData::instance().AppVer, url);
	if (-1 == bNeedUpdate)
	{
		QMessageBox::critical(nullptr, "Error", "服务器未连接,请检查网络！");
		return -1;
	}
	else if (1 == bNeedUpdate)
	{
		QMessageBox::information(nullptr, "Tips", "有新版,点击 是 更新", QMessageBox::StandardButton::Yes);
		bool updateSuccess = appUpdate.update();
		QMessageBox::information(nullptr, "Tips", updateSuccess ? "更新成功,点击 是 重启" : "更新失败,点击 是 重启",
		                         QMessageBox::StandardButton::Yes);
		return 1;
	}
	return 0;
}

int main(int argc, char* argv[])
{
	// 设置全局未处理异常过滤器
	SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)AppExceptionCallback);

	QApplication a(argc, argv);

	// 日志落盘：之后所有 qDebug/qInfo/qWarning/qCritical 都写 log/app_yyyyMMdd.log
	AppLog::install();

	AppInit init;

	static QSharedMemory singleton(a.applicationName());
	if (!singleton.create(1))
	{
		QMessageBox::critical(NULL, a.applicationName(), "程序已运行，不能同时运行两个程序!");
		/*HWND hwnd = FindWindowW(NULL, a.applicationName().toStdWString().c_str());
		if (hwnd)
		{
		    ShowWindow(hwnd, SW_SHOWMAXIMIZED);
		}*/

		exit(0);
	}

#ifndef DEBUG
	int bNeedRestart = updateApp();
	if (0 != bNeedRestart)
		return 0;
#endif // !_DEBUG

	Printer w;
	w.show();
	return a.exec();
}
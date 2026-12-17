#include "AppInit.h"
#include <QString>
#include <QDir>
#include <QMessageBox>
#include <QDebug>
#include <exception>
#include <cstdlib>
#include "Utils.hpp"
#include <QSettings>
#include <QTextCodec>
#include "AppData/AppData.h"

#include "Config/Config.h"
#include "ConfigEnv.h"
#include "Service/LabelFieldService.h"
#include "Service/PkgTypeService.h"

#pragma execution_character_set("utf-8")

AppInit::AppInit()
{
	static std::once_flag flag;
	std::call_once(flag, [&]() {
		createDir();
		loadCfg();
		try
		{
			Config::validate();
		}
		catch (const std::exception& e)
		{
			QMessageBox::critical(nullptr, "配置错误", QString::fromUtf8(e.what()));
			std::exit(1);
		}
		if (Config::authToken.empty())
			qWarning("WARNING: LABEL_AUTH_TOKEN 未配置且 LABEL_AUTH_REQUIRED=0，调用 LabelServer 的鉴权已关闭");

		initFromDB();
	});
}

void AppInit::initFromDB()
{
	AppData::instance().labelFieldZHMapper["固定"] = {"固定", "fixed"};

	LabelFieldService srv;
	const auto& vec = srv.getLabelField();
	for (const auto& f : vec)
	{
		AppData::instance().labelFieldZHMapper[f.fieldZH] = f;
		AppData::instance().labelFieldENMapper[f.fieldEN] = f;
	}

	PkgTypeService pkgSrv;
	const auto& pkgTypes = pkgSrv.getPkgType();
	for (const auto& t : pkgTypes)
	{
		AppData::instance().pkgTypeMapper[t.pkgTypeZH] = t.pkgTypeEN;
	}
}

void AppInit::createDir()
{
	QDir dir;
	dir.mkpath(Utils::resourcePath("log"));
	dir.mkpath(Utils::resourcePath("img"));
	dir.mkpath(Utils::resourcePath("record"));
}

void AppInit::loadCfg()
{
	QString filePath = Utils::resourcePath("cfg.ini");
	QSettings settings(filePath, QSettings::Format::IniFormat);
	settings.setIniCodec(QTextCodec::codecForName("UTF-8"));

	QStringList lst = settings.value("/LINE_LABLES", "").toStringList();
	for (int i = 0, length = lst.size(); i < length; i++)
	{
		QStringList l = lst.at(i).split(":", Qt::SkipEmptyParts);
		if (l.size() < 3)
			continue;
		AppData::instance().lineLabels.push_back(
		    {std::string(l[0].toUtf8()), std::string(l[1].toUtf8()), std::string(l[2].toUtf8())});
	}

	AppData::instance().printEmptyPage = settings.value("/PRINT_EMPTY_PAGE", true).toBool();
	AppData::instance().printSample = settings.value("/PRINT_SAMPLE", true).toBool();
	AppData::instance().savePrintContent = settings.value("/PRINT_CONTENT", true).toBool();
	AppData::instance().remoteDataFrm = settings.value("/REMOTE_DATA_FRM", "MES").toString();

	// 优先级：环境变量 > cfg.ini；兼容旧配置键 DB_IP，新键为 LABEL_SERVER_HOST
	if (!ConfigEnv::exists("LABEL_SERVER_HOST") && !ConfigEnv::exists("DB_IP"))
	{
		QString host = settings.value("/LABEL_SERVER_HOST", "").toString().trimmed();
		if (host.isEmpty())
			host = settings.value("/DB_IP", "").toString().trimmed();
		if (!host.isEmpty())
			Config::serverHost = std::string(host.toUtf8());
	}

	// 鉴权 token：优先环境变量 LABEL_AUTH_TOKEN，其次 cfg.ini
	if (!ConfigEnv::exists("LABEL_AUTH_TOKEN"))
	{
		const QString token = settings.value("/LABEL_AUTH_TOKEN", "").toString().trimmed();
		if (!token.isEmpty())
			Config::authToken = std::string(token.toUtf8());
	}

	if (!ConfigEnv::exists("LABEL_SRV_PORT"))
	{
		if (settings.contains("/LABEL_SRV_PORT"))
		{
			Config::srvPort = settings.value("/LABEL_SRV_PORT", Config::srvPort).toInt();
		}
		else
		{
			settings.setValue("/LABEL_SRV_PORT", Config::srvPort);
		}
	}

	if (!ConfigEnv::exists("HTTP_TIMEOUT_MS"))
	{
		if (settings.contains("/HTTP_TIMEOUT_MS"))
		{
			Config::httpTimeoutMs = settings.value("/HTTP_TIMEOUT_MS", Config::httpTimeoutMs).toInt();
		}
		else
		{
			settings.setValue("/HTTP_TIMEOUT_MS", Config::httpTimeoutMs);
		}
	}
}

void AppInit::saveLineLabels()
{
	QString filePath = Utils::resourcePath("cfg.ini");
	QSettings settings(filePath, QSettings::Format::IniFormat);
	settings.setIniCodec(QTextCodec::codecForName("UTF-8"));

	QStringList lst;
	for (const auto& l : AppData::instance().lineLabels)
	{
		lst << QString::fromUtf8(l.toString().c_str());
	}
	settings.setValue("/LINE_LABLES", lst);
}

void AppInit::saveCfg()
{
	QString filePath = Utils::resourcePath("cfg.ini");
	QSettings settings(filePath, QSettings::Format::IniFormat);
	settings.setIniCodec(QTextCodec::codecForName("UTF-8"));
	settings.setValue("/PRINT_EMPTY_PAGE", AppData::instance().printEmptyPage);
	settings.setValue("/PRINT_SAMPLE", AppData::instance().printSample);
	settings.setValue("/PRINT_CONTENT", AppData::instance().savePrintContent);
	settings.setValue("/REMOTE_DATA_FRM", AppData::instance().remoteDataFrm);
}
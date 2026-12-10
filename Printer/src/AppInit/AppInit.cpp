#include "AppInit.h"
#include <QString>
#include <QDir>
#include "Utils.hpp"
#include <QSettings>
#include <QTextCodec>
#include "AppData/AppData.h"

#include "Config/Config.h"
#include "Service/ServiceHeader.h"
#include "Service/LabelFieldService.h"
#include "Service/PkgTypeService.h"

#pragma execution_character_set("utf-8")

AppInit::AppInit()
{
	static std::once_flag flag;
	std::call_once(flag, [&]() {
		createDir();
		loadCfg();
		initDB();		
		initFromDB();
		});
}

void AppInit::initDB()
{
	ConnectionPool<dbng<mysql>>::instance().init(5, Config::dbIP.c_str(), Config::dbUser, Config::dbPwd, Config::dbName, Config::timeout, Config::port);
}

void AppInit::initFromDB()
{
	AppData::instance().labelFieldZHMapper["固定"] = { 0,"固定","fixed" };

	LabelFieldService srv;
	const auto& vec = srv.getLabelField();
	for (const auto& f : vec)
	{
		AppData::instance().labelFieldZHMapper[QString::fromUtf8(f.fieldZH.c_str())] = f;
		AppData::instance().labelFieldENMapper[QString::fromUtf8(f.fieldEN.c_str())] = f;
	}

	PkgTypeService pkgSrv;
	const auto& pkgTypes = pkgSrv.getPkgType();
	for (const auto& t : pkgTypes)
	{
		AppData::instance().pkgTypeMapper[QString::fromUtf8(t.pkgTypeZH.c_str())] = QString::fromUtf8(t.pkgTypeEN.c_str());
	}
}

void AppInit::createDir()
{
	QDir dir;
	dir.mkpath(Utils::resourcePath("log"));
	dir.mkpath(Utils::resourcePath("img"));
	dir.mkpath(Utils::resourcePath("record"));
}

void  AppInit::loadCfg()
{
	QString filePath = Utils::resourcePath("cfg.ini");
	QSettings settings(filePath, QSettings::Format::IniFormat);
	settings.setIniCodec(QTextCodec::codecForName("UTF-8"));

	QStringList lst = settings.value("/LINE_LABLES", "").toStringList();
	for (int i = 0, length = lst.size(); i < length; i++)
	{
		QStringList l = lst.at(i).split(":", Qt::SkipEmptyParts);
		if (l.size() < 3) continue;
		AppData::instance().lineLabels.push_back({ std::string(l[0].toUtf8()),std::string(l[1].toUtf8()),std::string(l[2].toUtf8()) });
	}

	AppData::instance().printEmptyPage = settings.value("/PRINT_EMPTY_PAGE", true).toBool();
	AppData::instance().printSample = settings.value("/PRINT_SAMPLE", true).toBool();
	AppData::instance().savePrintContent = settings.value("/PRINT_CONTENT", true).toBool();
	AppData::instance().remoteDataFrm = settings.value("/REMOTE_DATA_FRM", "MES").toString();
	 
	QString db = settings.value("/DB_IP", "").toString();
	if (db.isEmpty())
	{
		Config::dbIP = "10.31.11.200";
		settings.setValue("/DB_IP", QString(Config::dbIP.c_str()));
	}
	else
	{
		Config::dbIP = std::string(db.toUtf8());
	}

	if (settings.contains("/LABEL_SRV_PORT"))
	{
		Config::srvPort = settings.value("/LABEL_SRV_PORT", Config::srvPort).toInt();
	}
	else
	{
		settings.setValue("/LABEL_SRV_PORT", Config::srvPort);
	}

	if (settings.contains("/HTTP_TIMEOUT_MS"))
	{
		Config::httpTimeoutMs = settings.value("/HTTP_TIMEOUT_MS", Config::httpTimeoutMs).toInt();
	}
	else
	{
		settings.setValue("/HTTP_TIMEOUT_MS", Config::httpTimeoutMs);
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
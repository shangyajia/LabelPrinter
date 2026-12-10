#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/MESWoInfo.h"
#include <QByteArray>

#include <QStringList>
#include <QJsonArray>

#include "mysql.hpp"
#include "dbng.hpp"

#include "Service/PkgRuleService.h"
#include "Service/GeneratedLabelService.h"
#include "Service/SerialNoService.h"
#include "Service/LotNoService.h"

class LabelGenService
{
public:
	/// <summary>
	/// 生成标签
	/// </summary>
	/// <param name="woId"></param>
	/// <param name="pkgType"></param>
	/// <param name="batchQty"></param>
	/// <param name="errMsg"></param>
	/// <param name="labelJson">出参：标签数组的紧凑 JSON 字符串（与存库内容一致，可直接用于响应，避免二次序列化）</param>
	/// <returns> JSON</returns>
	bool genLabel(const std::string& userId,const std::string& woId, const std::string& pkgType, int batchQty, const std::string& prodDate, std::string& errMsg, std::string& labelJson);


private:
	QStringList _getPkgRule(const std::string& custId, const QStringList& mesPkgTypes,std::string& snCmt);

	bool _checkPkgType(const std::shared_ptr<ormpp::dbng<ormpp::mysql>>& conn, const std::string& custId, const std::string& udePn,const QStringList& pkgRules, QString& curPkgType, QString& nextPkgType,QString& lastUserId);

	//bool _isPkgTypeSame(const QStringList& rules, QStringList lst);

	bool _saveGenedLabel(const std::shared_ptr<ormpp::dbng<ormpp::mysql>>& conn, const GeneratedLabel& genLabel);
};

class LabelGenServiceFac
{
public:
	LabelGenServiceFac()
	{
		IocContainer::RegisterSimple<LabelGenService>();
	}
};

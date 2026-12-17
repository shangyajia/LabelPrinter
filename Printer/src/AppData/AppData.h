#pragma once

#include <QHash>
#include "Struct/LabelField.h"
#include "Struct/LineLabel.h"

/**
 * @brief 应用全局配置 — 单例模式
 *
 * 通过 AppData::instance() 访问，防止意外拷贝。
 * 存储客户代码、线体标签、字段映射等全局配置。
 */
class AppData
{
public:
	static AppData& instance()
	{
		static AppData inst;
		return inst;
	}

	const QString AppVer = "1.4.2";

	QHash<QString, LabelField> labelFieldZHMapper;
	QHash<QString, LabelField> labelFieldENMapper;

	QMap<QString, QString> pkgTypeMapper;

	std::vector<LineLabel_t> lineLabels;

	QString customerId;    // 客户代码
	QString pol;           // 出货地
	QString packageType;   // 包装类型
	QString userID;        // 用户ID
	QString remoteDataFrm; // 远端数据来源

	bool printEmptyPage = true;   // 打印空白页
	bool printSample = true;      // 打印留样
	bool savePrintContent = true; // 保存打印内容

	QWidget* mainWidget = nullptr; // 窗口

private:
	AppData() = default;
	AppData(const AppData&) = delete;
	AppData& operator=(const AppData&) = delete;
};
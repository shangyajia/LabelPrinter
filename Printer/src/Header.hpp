#pragma once

#include <QString>
#include <map>
#include <QFont>
#include <QVector>
#include <QDebug>
#include <QRectF>
#include <QJsonObject>
#include <QJsonArray>
#include "AppData/AppData.h"

#pragma execution_character_set("utf-8")

enum class ItemCate : int
{
	NUL,
	QR,
	TXT,
	IMG,
	LINE,
	CIRCLE,
	RECT,
	Code128,
	Code39,
	EAN13,
	Code93,
	CodaBar,
	UPCA,
	UPCE
};

struct ItemCateConvert
{
	static QString getStrByItemCate(ItemCate itemCate)
	{
		int idx = static_cast<int>(itemCate);
		return ItemCateStr[idx];
	}

	static ItemCate getItemCateByStr(QString str)
	{
		if (ItemCateMap.find(str) == ItemCateMap.end())
			return ItemCate::NUL;
		return ItemCateMap.at(str);
	}

	static QStringList getItemCateBarCodeList() { return QStringList::fromVector(ItemCateStr.mid(3)); }

private:
	const static inline QVector<QString> ItemCateStr = {"NUL",    "QR",      "TXT",     "IMG",    "LINE",
	                                                    "CIRCLE", "RECT",    "Code128", "Code39", "EAN13",
	                                                    "Code93", "CodaBar", "UPCA",    "UPCE"};
	const static inline std::map<QString, ItemCate> ItemCateMap = {
	    {"NUL", ItemCate::NUL},     {"QR", ItemCate::QR},           {"TXT", ItemCate::TXT},
	    {"IMG", ItemCate::IMG},     {"LINE", ItemCate::LINE},       {"CIRCLE", ItemCate::CIRCLE},
	    {"RECT", ItemCate::RECT},   {"Code128", ItemCate::Code128}, {"Code39", ItemCate::Code39},
	    {"EAN13", ItemCate::EAN13}, {"Code93", ItemCate::Code93},   {"CodaBar", ItemCate::CodaBar},
	    {"UPCA", ItemCate::UPCA},   {"UPCE", ItemCate::UPCE},
	};
};

struct PaperSize
{
	double width = 0.0;
	double height = 0.0;

	friend QJsonObject& operator<<(QJsonObject& output, const PaperSize& dataInfo)
	{
		output.insert("PaperWidth", dataInfo.width);
		output.insert("PaperHeight", dataInfo.height);
		return output;
	}

	friend QJsonObject& operator>>(QJsonObject& input, PaperSize& dataInfo)
	{
		dataInfo.width = input.value("PaperWidth").toDouble();
		dataInfo.height = input.value("PaperHeight").toDouble();

		return input;
	}

	bool isEmpty() const { return qFuzzyCompare(width, 0.0) || qFuzzyCompare(height, 0.0); }
};

#define ContentType_Barcode 0x01
#define ContentType_Display 0x02

struct DataSource
{
	QString sourceCate = "固定"; // 数据源分类
	QString dataFmt;             // 数据格式
	bool readOnly = true;        // 只读
};

struct SubStr
{
	QString content;
	int relationalId = 0;
	int contentType = ContentType_Barcode | ContentType_Display;
	DataSource dataSource;

	friend QJsonObject& operator<<(QJsonObject& output, const SubStr& dataInfo)
	{
		output.insert("Content", dataInfo.content);
		output.insert("RelationalId", dataInfo.relationalId);
		output.insert("ContentType", dataInfo.contentType);

		QJsonObject obj;
		obj.insert("cate", dataInfo.dataSource.sourceCate);
		obj.insert("dataFmt", dataInfo.dataSource.dataFmt);
		obj.insert("readOnly", dataInfo.dataSource.readOnly);

		output.insert("DataSource", obj);

		return output;
	}

	friend QJsonObject& operator>>(QJsonObject& input, SubStr& dataInfo)
	{
		// 缺字段时保留原值，不要覆盖成 0/空串
		// （属性对话框会把同一个 SubStr 反复读进来，覆盖会把没写的字段清掉）
		if (input.contains("Content"))
		{
			dataInfo.content = input.value("Content").toString();
		}
		dataInfo.relationalId = input.value("RelationalId").toInt(dataInfo.relationalId);
		dataInfo.contentType = input.value("ContentType").toInt(dataInfo.contentType);

		const QJsonObject obj = input.value("DataSource").toObject();
		if (!obj.isEmpty())
		{
			dataInfo.dataSource.sourceCate = obj.value("cate").toString(dataInfo.dataSource.sourceCate);
			dataInfo.dataSource.dataFmt = obj.value("dataFmt").toString(dataInfo.dataSource.dataFmt);
			dataInfo.dataSource.readOnly = obj.value("readOnly").toBool(dataInfo.dataSource.readOnly);
		}

		return input;
	}

	void updateDataFrmSource(const QJsonObject& json, QString& err)
	{
		// "固定"内容不来自数据源，本来就没东西可更新，不算错误
		if (dataSource.sourceCate.isEmpty() || "固定" == dataSource.sourceCate)
		{
			return;
		}

		// value() 而不是 operator[]：未知字段名不应该往全局映射表里插一个默认项（键会无界增长）
		const auto field = AppData::instance().labelFieldZHMapper.value(dataSource.sourceCate);

		if (field.fieldEN.isEmpty())
		{
			err = QString("未知的数据源字段：%1").arg(dataSource.sourceCate);
			return;
		}

		const QString fieldEN = field.fieldEN;
		if (!json.contains(fieldEN))
		{
			err = QString("%1 无法更新").arg(fieldEN);
			return;
		}

		content = json.value(fieldEN).toString();
	}
};

enum class TextPos : int
{
	NUL,
	Top,
	Bottom
};

enum class QRSecurityLevel : int
{
	L = 1,
	M,
	Q,
	H
};

enum class QRInputMode : int
{
	Data = 0,
	Unicode,
	GS1
};

enum class Authority
{
	NUL,
	Primary,      // 初级
	Intermediate, // 中级
	Senior,       // 高级
};

struct TxtDispaly
{
	QString content;
	QFont font = QFont("Arial", 20);
	Qt::Alignment alignment = Qt::AlignCenter;
	TextPos txtPos = TextPos::Bottom;
	double vOffsetMM = 0.0;
	int vOffsetPixel = 0;

	friend QJsonObject& operator<<(QJsonObject& output, const TxtDispaly& dataInfo)
	{
		output.insert("TxtDisplayContent", dataInfo.content);
		output.insert("TxtDisplayFont", dataInfo.font.toString());
		output.insert("TxtDisplayAlignment", static_cast<int>(dataInfo.alignment));
		output.insert("TxtDisplayTxtPos", static_cast<int>(dataInfo.txtPos));
		output.insert("TxtDisplayVOffsetMM", dataInfo.vOffsetMM);
		output.insert("TxtDisplayVOffsetPixel", dataInfo.vOffsetPixel);

		return output;
	}

	friend QJsonObject& operator>>(QJsonObject& input, TxtDispaly& dataInfo)
	{
		dataInfo.content = input.value("TxtDisplayContent").toString(dataInfo.content);

		// 空串 fromString 会得到无效字体（字号/字族全丢）
		const QString fontStr = input.value("TxtDisplayFont").toString();
		if (!fontStr.isEmpty())
		{
			dataInfo.font.fromString(fontStr);
		}

		dataInfo.alignment =
		    static_cast<Qt::Alignment>(input.value("TxtDisplayAlignment").toInt(static_cast<int>(dataInfo.alignment)));
		dataInfo.txtPos =
		    static_cast<TextPos>(input.value("TxtDisplayTxtPos").toInt(static_cast<int>(dataInfo.txtPos)));
		dataInfo.vOffsetMM = input.value("TxtDisplayVOffsetMM").toDouble(dataInfo.vOffsetMM);
		dataInfo.vOffsetPixel = input.value("TxtDisplayVOffsetPixel").toInt(dataInfo.vOffsetPixel);
		return input;
	}
};

struct PrintItemData
{
	// ver 2：坐标为"设计像素"（mm × 屏幕dpi/25.4，不含视图缩放），跨窗口/显示器稳定。
	// ver 1：旧版坐标把当时的视图缩放烙进了几何，无法反推，只能按原样加载
	int ver = 2;
	ItemCate itemCate = ItemCate::NUL;
	int id = 0;
	QRectF boundingRect;
	QString content;
	QVector<SubStr> subStr; // 子串
	TxtDispaly txtDisplay;
	qreal rotationAngle = 0.0;
	QRSecurityLevel qrSecurityLevel = QRSecurityLevel::H;
	QRInputMode qrInputMode = QRInputMode::Data;

	QString getDisplayContent()
	{
		txtDisplay.content.clear();

		for (const auto& sub : subStr)
		{
			if (sub.contentType & ContentType_Display)
			{
				txtDisplay.content += sub.content;
			}
		}
		return txtDisplay.content;
	}

	QString getContent()
	{
		content.clear();
		for (const auto& sub : subStr)
		{
			if (sub.contentType & ContentType_Barcode)
			{
				content += sub.content;
			}
		}
		return content;
	}

	void updateSubStrDataFrmSource(const QJsonObject& json, QString& err)
	{
		for (auto& sub : subStr)
		{
			sub.updateDataFrmSource(json, err);
		}
	}

	friend QJsonObject& operator<<(QJsonObject& output, const PrintItemData& dataInfo)
	{
		output.insert("Ver", dataInfo.ver);
		output.insert("RotationAngle", dataInfo.rotationAngle);
		output.insert("Cate", ItemCateConvert::getStrByItemCate(dataInfo.itemCate));
		output.insert("ID", dataInfo.id);

		QJsonObject rectJson;
		rectJson.insert("x", dataInfo.boundingRect.x());
		rectJson.insert("y", dataInfo.boundingRect.y());
		rectJson.insert("width", dataInfo.boundingRect.width());
		rectJson.insert("height", dataInfo.boundingRect.height());
		output.insert("Rect", rectJson);

		QJsonObject PrintItemJson;
		PrintItemJson.insert("Txt", dataInfo.content);
		PrintItemJson.insert("Font", dataInfo.txtDisplay.font.toString());
		PrintItemJson.insert("Alignment", static_cast<int>(dataInfo.txtDisplay.alignment));
		PrintItemJson.insert("TxtPos", static_cast<int>(dataInfo.txtDisplay.txtPos));
		PrintItemJson.insert("VOffsetMM", dataInfo.txtDisplay.vOffsetMM);
		PrintItemJson.insert("VOffsetPixel", dataInfo.txtDisplay.vOffsetPixel);

		output.insert("Content", PrintItemJson);

		QJsonArray subStrArray;

		for (int i = 0; i < dataInfo.subStr.size(); ++i)
		{
			QJsonObject subJson;
			subJson << dataInfo.subStr[i];

			subStrArray.append(subJson);
		}
		output.insert("SubStrArray", subStrArray);
		output.insert("QRInputMode", static_cast<int>(dataInfo.qrInputMode));
		output.insert("QRSecurityLevel", static_cast<int>(dataInfo.qrSecurityLevel));

		return output;
	}

	friend QJsonObject& operator>>(QJsonObject& input, PrintItemData& dataInfo)
	{
		// 老模板没有 Ver 字段（等于 1），这里给默认值；版本不认识时不要静默解析
		dataInfo.ver = input.value("Ver").toInt(1);

		if (1 != dataInfo.ver && 2 != dataInfo.ver)
		{
			qWarning("PrintItemData: 不支持的模板版本 %d（仅支持 1/2），元素将被跳过", dataInfo.ver);
			dataInfo.itemCate = ItemCate::NUL; // 让上层按"未知元素"跳过，而不是当成合法元素
			return input;
		}

		{
			dataInfo.rotationAngle = input.value("RotationAngle").toDouble(dataInfo.rotationAngle);
			dataInfo.itemCate = ItemCateConvert::getItemCateByStr(input.value("Cate").toString());
			dataInfo.id = input.value("ID").toInt(dataInfo.id);
			QJsonObject rectJson = input.value("Rect").toObject();
			dataInfo.boundingRect.setX(rectJson.value("x").toDouble(dataInfo.boundingRect.x()));
			dataInfo.boundingRect.setY(rectJson.value("y").toDouble(dataInfo.boundingRect.y()));
			dataInfo.boundingRect.setWidth(rectJson.value("width").toDouble(dataInfo.boundingRect.width()));
			dataInfo.boundingRect.setHeight(rectJson.value("height").toDouble(dataInfo.boundingRect.height()));
			QJsonObject PrintItemJson = input.value("Content").toObject();
			dataInfo.content = PrintItemJson.value("Txt").toString(dataInfo.content);

			const QString fontStr = PrintItemJson.value("Font").toString();
			if (!fontStr.isEmpty())
			{
				// 空串 fromString 会把 QFont 变成无效字体，绘制时字全丢
				dataInfo.txtDisplay.font.fromString(fontStr);
			}
			dataInfo.txtDisplay.alignment = static_cast<Qt::Alignment>(
			    PrintItemJson.value("Alignment").toInt(static_cast<int>(dataInfo.txtDisplay.alignment)));
			dataInfo.txtDisplay.txtPos =
			    static_cast<TextPos>(PrintItemJson.value("TxtPos").toInt(static_cast<int>(dataInfo.txtDisplay.txtPos)));
			dataInfo.txtDisplay.vOffsetMM = PrintItemJson.value("VOffsetMM").toDouble(dataInfo.txtDisplay.vOffsetMM);
			dataInfo.txtDisplay.vOffsetPixel =
			    PrintItemJson.value("VOffsetPixel").toInt(dataInfo.txtDisplay.vOffsetPixel);

			// 解析前先清空，否则对同一个对象二次解析会把这个元素的子串翻倍
			dataInfo.subStr.clear();

			QJsonArray subStrArray = input.value("SubStrArray").toArray();
			for (int i = 0; i < subStrArray.size(); ++i)
			{
				QJsonObject subJson = subStrArray[i].toObject();
				SubStr sub;
				subJson >> sub;

				dataInfo.subStr.append(sub);
			}

			dataInfo.qrInputMode =
			    static_cast<QRInputMode>(input.value("QRInputMode").toInt(static_cast<int>(dataInfo.qrInputMode)));
			dataInfo.qrSecurityLevel = static_cast<QRSecurityLevel>(
			    input.value("QRSecurityLevel").toInt(static_cast<int>(dataInfo.qrSecurityLevel)));

			// ver 1/2 的解析相同（ver 1 的旧坐标无法反推掉当年的 zoom，按原样加载），
			// 载入后统一按当前版本对待，保存时 operator<< 写出 ver=2
			dataInfo.ver = 2;
		}

		return input;
	}
};

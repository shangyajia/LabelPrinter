#pragma once

/// MES WebService 响应解析：业务失败返回 {"Type":2,"Message":"...","Data":null}。
/// iguana 遇 null 会抛异常并丢失业务错误信息，故先用 Qt 解析取 Type/Message，再剔除 null 交给 iguana。
/// 勿用字符串 replace("null","\"\"") 兜底（会改写合法文本）。

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonParseError>
#include <QString>

#include <string>

/// 递归剔除 JSON 中的 null/undefined（删除而非替换占位值：iguana 跳过缺失字段、保持默认，对任何目标类型都安全）。
/// 数组内 null 元素直接丢弃。
inline QJsonValue stripJsonNull(const QJsonValue& v)
{
	switch (v.type())
	{
	case QJsonValue::Object:
	{
		QJsonObject out;
		const QJsonObject& src = v.toObject();
		for (auto it = src.constBegin(); it != src.constEnd(); ++it)
		{
			if (it.value().isNull() || it.value().isUndefined())
				continue;
			out.insert(it.key(), stripJsonNull(it.value()));
		}
		return out;
	}
	case QJsonValue::Array:
	{
		QJsonArray out;
		for (const auto& e : v.toArray())
		{
			if (e.isNull() || e.isUndefined())
				continue;
			out.append(stripJsonNull(e));
		}
		return out;
	}
	default:
		return v;
	}
}

/// @brief 剔除 null 后输出紧凑 JSON（UTF-8），供 iguana::from_json 使用。
/// @param v 对象或数组节点
inline std::string toCompactJsonNoNull(const QJsonValue& v)
{
	const QJsonValue cleaned = stripJsonNull(v);
	QJsonDocument doc = cleaned.isArray() ? QJsonDocument(cleaned.toArray()) : QJsonDocument(cleaned.toObject());

	return doc.toJson(QJsonDocument::Compact).toStdString();
}

/// @brief MES 响应解析结果
struct MesResponse
{
	bool ok = false;      ///< 原始 JSON 是否解析成功
	int type = 0;         ///< MES 返回码，0 表示成功
	std::string message;  ///< MES 返回信息（业务失败时含原因，如"查無此工單。"）
	bool hasData = false; ///< Data 节点是否存在且为对象/数组（null 时为 false）
	QJsonValue data;      ///< Data 节点（仅 hasData 为 true 时有效）
	std::string error;    ///< JSON 解析失败原因（ok 为 false 时有效）
};

/// @brief 解析 MES 响应字符串。Data 为 null 不会抛异常，Type/Message 始终可用。
inline MesResponse parseMesResponse(const QString& resData)
{
	MesResponse ret;

	if (resData.isEmpty())
	{
		ret.error = "MES 响应为空";
		return ret;
	}

	QJsonParseError parseErr;
	QJsonDocument doc = QJsonDocument::fromJson(resData.toUtf8(), &parseErr);
	if (parseErr.error != QJsonParseError::NoError || !doc.isObject())
	{
		ret.error = std::string("JSON 格式错误(offset ") + std::to_string(parseErr.offset) +
		            "):" + parseErr.errorString().toStdString();
		return ret;
	}

	const QJsonObject& obj = doc.object();
	ret.ok = true;
	// 上游可能把 Type 写成字符串 "2"（toInt 对字符串返回 0 会误判成功），需显式兼容。
	const QJsonValue tv = obj.value("Type");
	if (tv.isString())
	{
		bool ok = false;
		const int n = tv.toString().toInt(&ok);
		ret.type = ok ? n : -1;
	}
	else
	{
		ret.type = tv.toInt(0);
	}
	ret.message = obj.value("Message").toString().toStdString();

	const QJsonValue& data = obj.value("Data");
	ret.hasData = data.isObject() || data.isArray();
	if (ret.hasData)
		ret.data = data;

	return ret;
}

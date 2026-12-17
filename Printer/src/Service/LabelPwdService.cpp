#include "LabelPwdService.h"
#include "HttpService.h"
#include <QDebug>

#pragma execution_character_set("utf-8")

LabelPwd LabelPwdService::getUserPermission(const QString& userId, const QString& pwd, QString* error)
{
	LabelPwd result;
	if (error)
		error->clear();

	HttpService http;
	QString err;
	QByteArray byteArr = http.getUserPermission(userId, pwd, err);
	if (byteArr.isEmpty())
	{
		// 网络/服务端异常（如 Connection closed）不能当成账号密码错误静默吞掉
		if (err.isEmpty())
			err = QStringLiteral("服务端未返回数据");
		qWarning("LabelPwdService::getUserPermission failed: %s", qUtf8Printable(err));
		if (error)
			*error = err;
		return result;
	}

	const QJsonArray& jsonArr = HttpServiceHelper::parse(byteArr, err);
	if (jsonArr.isEmpty())
	{
		if (!err.isEmpty())
		{
			qWarning("LabelPwdService::getUserPermission parse failed: %s", qUtf8Printable(err));
			if (error)
				*error = err;
		}
		return result;
	}

	const QJsonObject obj = jsonArr.at(0).toObject();
	result.userId = obj["userId"].toString();
	result.userName = obj["userName"].toString();
	result.permission = obj["permission"].toInt();
	return result;
}
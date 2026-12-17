#pragma once
#include "Struct/LabelPwd.h"

class LabelPwdService
{
public:
	/// @param error 非空时输出失败原因；为空表示请求成功但无匹配账号（账号或密码错误）
	LabelPwd getUserPermission(const QString& userId, const QString& pwd, QString* error = nullptr);
};

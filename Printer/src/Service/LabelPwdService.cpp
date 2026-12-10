#include "LabelPwdService.h"

#pragma execution_character_set("utf-8")

LabelPwd LabelPwdService::getUserPermission(const std::string& userId, const std::string& pwd)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return LabelPwd();

	const auto& ret = conn->query_s<LabelPwd>("userId = ? and pwd = ?", userId, pwd);
	if (ret.empty()) return LabelPwd();

	return ret.front();
}
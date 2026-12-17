#include "LabelPwdService.h"
#include "DbUtil.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

LabelPwdServiceFac labelPwdServiceFac;

std::vector<LabelPwd> LabelPwdService::getUserPwd(const std::string& userId, const std::string& pwd)
{
	return fetchOrEmpty<LabelPwd>([&](std::shared_ptr<dbng<mysql>> conn) {
		return conn->query_s<LabelPwd>("userId = ?  AND pwd = ?", userId, pwd);
	});
}

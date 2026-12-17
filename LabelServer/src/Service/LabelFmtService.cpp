#include "LabelFmtService.h"
#include "DbUtil.h"
#pragma execution_character_set("utf-8")

LabelFmtServiceFac labelFmtServiceFac;

bool LabelFmtService::saveLabelFmt(const LabelFmt& labelFmt)
{
	auto conn = connection_pool<dbng<mysql>>::instance().get();
	if (nullptr == conn)
		return false;

	return conn->replace(labelFmt) > 0;
}

std::vector<LabelFmt> LabelFmtService::loadLabelFmt(const std::string& customerCode, const std::string& pol,
                                                    const std::string& labelType)
{

	return fetchOrEmpty<LabelFmt>([&](std::shared_ptr<dbng<mysql>> conn) {
		return conn->query_s<LabelFmt>("customerCode = ? and pol = ? and labelType = ?", customerCode, pol, labelType);
	});
}

std::vector<LabelCustomerPOL> LabelFmtService::getAllCustomerPOL()
{
	return fetchOrEmpty<LabelCustomerPOL>(
	    [&](std::shared_ptr<dbng<mysql>> conn) { return conn->query_s<LabelCustomerPOL>(); });
}

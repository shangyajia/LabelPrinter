#include "LabelService.h"

#pragma execution_character_set("utf-8")

bool LabelService::saveLabelFmt(const LabelFmt& labelFmt)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return false;

	return conn->replace(labelFmt) > 0;
}

std::string LabelService::loadLabelFmt(const std::string& customerCode, const std::string& pol, const std::string& labelType)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return "";

	const auto& ret = conn->query_s<std::tuple<std::string>>("select fmt from label_format where customerCode = ? and pol = ? and labelType = ?", customerCode, pol, labelType);

	if (ret.empty()) return "";

	return  std::get<0>(ret.front());
}

std::vector<LabelCustomerPOL> LabelService::getAllCustomerPOL()
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return {};
	return conn->query_s<LabelCustomerPOL>();
}

void LabelService::loadCustomerPOL(std::map<std::string, std::vector<std::string>>& ret)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return;

	std::string sql = "select customerCode,pol from label_format order by customerCode";

	const auto& vec = conn->query_s<std::tuple<std::string, std::string>>(sql);

	std::string customerCode, pol;
	for (const auto& t : vec)
	{
		customerCode = std::get<0>(t);
		pol = std::get<1>(t);

		if (ret.contains(customerCode))
		{
			ret[customerCode].push_back(pol);
		}
		else
		{
			ret[customerCode] = { pol };
		}
	}
}
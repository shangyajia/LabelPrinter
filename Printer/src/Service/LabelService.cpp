#include "LabelService.h"

#include "HttpService.h"

#pragma execution_character_set("utf-8")

bool LabelService::saveLabelFmt(const LabelFmt& labelFmt)
{
	HttpService http;
	QString err;
	return http.saveLabelFmt(labelFmt, err);
}

QString LabelService::loadLabelFmt(const QString& customerCode, const QString& pol, const QString& labelType)
{
	HttpService http;
	QString err;
	QByteArray byteArr = http.getLabelFmt(customerCode, pol, labelType, err);

	if (byteArr.isEmpty())
		return "";

	const QJsonArray& jsonArr = HttpServiceHelper::parse(byteArr, err);
	if (jsonArr.isEmpty())
		return "";

	const QJsonObject obj = jsonArr.at(0).toObject();
	return obj["fmt"].toString();
}

std::vector<LabelCustomerPOL> LabelService::getAllCustomerPOL()
{
	std::vector<LabelCustomerPOL> result;

	QString err;
	HttpService http;
	QByteArray byteArr = http.getAllCustomerPOL(err);
	if (byteArr.isEmpty())
		return result;

	const QJsonArray jsonArr = HttpServiceHelper::parse(byteArr, err);

	for (const QJsonValue& value : jsonArr)
	{
		const QJsonObject obj = value.toObject();
		LabelCustomerPOL custPol;
		custPol.customerCode = obj.value("customerCode").toString();
		custPol.pol = obj.value("pol").toString();
		custPol.labelType = obj.value("labelType").toString();
		result.push_back(custPol);
	}
	return result;
}

void LabelService::loadCustomerPOL(std::map<QString, std::vector<QString>>& ret)
{

	const auto& vec = getAllCustomerPOL();

	for (const auto& custPol : vec)
	{
		if (ret.contains(custPol.customerCode))
		{
			ret[custPol.customerCode].push_back(custPol.pol);
		}
		else
		{
			ret[custPol.customerCode] = {custPol.pol};
		}
	}
}
#include "PkgTypeService.h"
#include "HttpService.h"
#pragma execution_character_set("utf-8")

std::vector<PkgType> PkgTypeService::getPkgType()
{
	std::vector<PkgType> result;

	QString err;
	HttpService http;
	QByteArray byteArr = http.getPkgType(err);
	if (byteArr.isEmpty())
		return result;

	const QJsonArray jsonArr = HttpServiceHelper::parse(byteArr, err);

	for (const QJsonValue& value : jsonArr)
	{
		const QJsonObject obj = value.toObject();
		PkgType pkg;
		pkg.pkgTypeEN = obj.value("pkgTypeEN").toString();
		pkg.pkgTypeZH = obj.value("pkgTypeZH").toString();
		result.push_back(pkg);
	}
	return result;
}
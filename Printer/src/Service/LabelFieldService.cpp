#include "LabelFieldService.h"

#include "HttpService.h"

#pragma execution_character_set("utf-8")

std::vector<LabelField> LabelFieldService::getLabelField()
{
	std::vector<LabelField> result;

	QString err;
	HttpService http;
	QByteArray byteArr = http.getLabelField(err);
	if (byteArr.isEmpty())
		return result;

	const QJsonArray jsonArr = HttpServiceHelper::parse(byteArr, err);

	for (const QJsonValue& value : jsonArr)
	{
		const QJsonObject obj = value.toObject();
		LabelField field;
		field.fieldZH = obj.value("fieldZH").toString();
		field.fieldEN = obj.value("fieldEN").toString();
		result.push_back(field);
	}
	return result;
}
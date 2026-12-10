#include "LabelFieldService.h"

#pragma execution_character_set("utf-8")

std::vector<LabelField> LabelFieldService::getLabelField()
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<LabelField>();

	return conn->query_s<LabelField>();
}
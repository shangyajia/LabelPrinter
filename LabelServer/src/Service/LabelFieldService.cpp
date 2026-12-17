#include "LabelFieldService.h"
#include "DbUtil.h"
#include "../IOC/IOC.hpp"

#pragma execution_character_set("utf-8")

LabelFieldServiceFac labelFieldServiceFac;

std::vector<LabelField> LabelFieldService::getLabelField()
{
	return fetchOrEmpty<LabelField>([&](std::shared_ptr<dbng<mysql>> conn) { return conn->query_s<LabelField>(); });
}

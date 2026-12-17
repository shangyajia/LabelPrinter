#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct PESCreateLabel
{
	int64_t id = 0;
	std::string lineId;
	std::string woId;
	std::string pn;
	std::string packageType;
	int isCombinedBox = 0;
	int isPrinted = 0;
	std::string createTime;
};

REFLECTION_WITH_NAME(PESCreateLabel, "label_pes_create", id, lineId, woId, pn, packageType, isCombinedBox, isPrinted,
                     createTime)
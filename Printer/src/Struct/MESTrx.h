#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct MESTrx
{
	int64_t id = 0;
	std::string woId;
	std::string customerCode;
	std::string pol;
	std::string packageType;
	int rxType = 0;
	std::string rxRaw;
	std::string txRaw;
};

REFLECTION_WITH_NAME(MESTrx, "label_mes_trx",
	id,
	woId,
	customerCode,
	pol,
	packageType,
	rxType,
	rxRaw,
	txRaw
)
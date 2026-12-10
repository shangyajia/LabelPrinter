#pragma once

#include <string>

#include "dbng.hpp"

struct OpenWoInfo
{
	std::string OriLineId;
	std::string LineId;
	std::string UdePn;
	std::string WoId;
	std::string WoQty;
	std::string CustomerPo;
	std::string CustomerId;
	std::string ShipDate;
};


REFLECTION(OpenWoInfo,
	OriLineId,
	LineId,
	UdePn,
	WoId,
	WoQty,
	CustomerPo,
	CustomerId,
	ShipDate
)



#pragma once

#include <string>

#include "dbng.hpp"

struct PrintedQtyRec
{	
	std::string customerPo;
	std::string customerCode;
	std::string udePn;
	int qty = 0;
};

REFLECTION_WITH_NAME(PrintedQtyRec, "printed_qty_rec",
	customerPo,
	customerCode,
	udePn,
	qty
)

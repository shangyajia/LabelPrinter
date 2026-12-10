#pragma once
#include "ServiceHeader.h"

#include "Struct/PESCreateLabel.h"

#include "Struct/LineLabel.h"

class PESCreateLabelService
{
public:
	std::vector<PESCreateLabel> getUnprintedLabel(const std::vector<LineLabel_t>& labels);

	bool updateLabelPrinted(int id);
};

#pragma once
#include "ServiceHeader.h"

#include "Struct/LabelFmt.h"

class LabelService
{
public:
	bool saveLabelFmt(const LabelFmt& labelFmt);

	std::string loadLabelFmt(const std::string& customerCode, const std::string& pol, const std::string& labelType);

	std::vector<LabelCustomerPOL> getAllCustomerPOL();

	void loadCustomerPOL(std::map<std::string, std::vector<std::string> >& ret);
};

#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/LabelFmt.h"

class LabelFmtService
{
public:
	bool saveLabelFmt(const LabelFmt& labelFmt);

	std::vector<LabelFmt> loadLabelFmt(const std::string& customerCode, const std::string& pol,
	                                   const std::string& labelType);

	std::vector<LabelCustomerPOL> getAllCustomerPOL();
};

class LabelFmtServiceFac
{
public:
	LabelFmtServiceFac() { IocContainer::RegisterSimple<LabelFmtService>(); }
};

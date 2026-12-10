#pragma once
#include <string>
#include "Service/ServiceHeader.h"

struct LabelCustomerPOL
{
	std::string customerCode;
	std::string pol;
	std::string labelType;
};

//REFLECTION_WITH_NAME(LabelCustomerPOL, "label_format",
//	customerCode,
//	pol,
//	labelType
//)

REFLECTION_WITH_NAME(LabelCustomerPOL, "label_format",
	customerCode,
	pol,
	labelType
)

struct LabelFmt :public LabelCustomerPOL
{
	int64_t id = 0;
	std::string fmt;
	std::string lastModifyUser;
	std::string lastModifyTime;
};

REGISTER_AUTO_KEY(LabelFmt, id)

REGISTER_CONFLICT_KEY(LabelFmt, customerCode, pol, labelType)

//REFLECTION_WITH_NAME(LabelFmt, "label_format",
//	id,
//	customerCode,
//	pol,
//	labelType,
//	fmt,
//	lastModifyUser,
//	lastModifyTime
//)

REFLECTION_WITH_NAME(LabelFmt, "label_format",
	id,
	customerCode,
	pol,
	labelType,
	fmt,
	lastModifyUser,
	lastModifyTime
)
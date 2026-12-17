#pragma once
#include <QString>

struct LabelCustomerPOL
{
	QString customerCode;
	QString pol;
	QString labelType;
};

struct LabelFmt : public LabelCustomerPOL
{
	int64_t id = 0;
	QString fmt;
	QString lastModifyUser;
	QString lastModifyTime;
};

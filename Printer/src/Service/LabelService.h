#pragma once
#include <map>
#include <vector>
#include "Struct/LabelFmt.h"

class LabelService
{
public:
	bool saveLabelFmt(const LabelFmt& labelFmt);

	QString loadLabelFmt(const QString& customerCode, const QString& pol, const QString& labelType);

	std::vector<LabelCustomerPOL> getAllCustomerPOL();

	void loadCustomerPOL(std::map<QString, std::vector<QString>>& ret);
};

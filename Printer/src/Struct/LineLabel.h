#pragma once
#include <string>

struct LineLabel_t
{
	std::string lineId;
	std::string pn;
	std::string pkgType;

	bool isEmpty() const
	{
		return lineId.empty() || pn.empty() || pkgType.empty();
	}

	std::string toString() const
	{
		return lineId + ":" + pn + ":" + pkgType;
	}

	bool operator==(const LineLabel_t& rhs) const
	{
		return this->lineId == rhs.lineId && this->pn == rhs.pn && this->pkgType == rhs.pkgType;
	}
};

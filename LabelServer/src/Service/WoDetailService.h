#pragma once

#include "../IOC/IOC.hpp"
#include "Struct/MESWoInfo.h"

#include <QByteArray>

class WoDetailService
{
public:
	MESWoInfo getWodetail(const std::string& woId, std::string& errMsg);

private:
	bool _getMESWoInfo(const QByteArray& byteArr, MESWoInfo& mesWoInfo, std::string& err);

};

class WoDetailServiceFac
{
public:
	WoDetailServiceFac()
	{
		IocContainer::RegisterSimple<WoDetailService>();
	}
};

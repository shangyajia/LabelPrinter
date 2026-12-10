#pragma once
#include "ServiceHeader.h"

#include "Struct/MESTrx.h"

class MESTrxService
{
public:
	bool insMESTrx(const MESTrx& trx);
	std::vector<MESTrx> getMESTrx(const std::string& woId, const std::string& customerCode, const std::string& pol, const std::string& packageType);
	MESTrx getMESTrxById(int id);
};

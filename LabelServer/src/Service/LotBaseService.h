#pragma once

#include <string>
#include <tuple>
#include "../IOC/IOC.hpp"
#include "connection_pool.hpp"
#include "dbng.hpp"
#include "mysql.hpp"
#include "Struct/LotBase.h"

class LotBaseService
{
public:
	template <class Conn> LotBase getLotBase(const Conn& conn, const std::string& custId)
	{
		if (!conn)
			return LotBase{};

		const auto& ret =
		    conn->query_s<std::tuple<int, int>>("SELECT base, lotLength FROM lot_base WHERE customerCode = ? ", custId);

		return ret.empty() ? LotBase{} : LotBase{std::get<0>(ret[0]), std::get<1>(ret[0])};
	}
};

class LotBaseServiceFac
{
public:
	LotBaseServiceFac() { IocContainer::RegisterSimple<LotBaseService>(); }
};

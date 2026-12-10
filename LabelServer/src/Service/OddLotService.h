#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "../IOC/IOC.hpp"
#include "SqlUtil.h"
#include "Struct/OddLot.h"

// 尾数读写必须复用调用方（LabelGenService）的事务连接：
// 不能直接从连接池取连接，否则尾数记录脱离事务，生成失败回滚时会留下孤儿数据。
namespace ormpp
{
	class mysql;	// dbng.hpp 已在 Struct/OddLot.h 中引入，此处只需声明 mysql
}
using OddLotDbConn = std::shared_ptr<ormpp::dbng<ormpp::mysql>>;

class OddLotService
{
public: 
	std::vector<OddLot> getOddLot(const OddLotDbConn& conn, const std::string& woId, const std::string& printPkgType);
	
	
	bool insertOddLot(const OddLotDbConn& conn, const std::vector<OddLot>& oddLots);

	// 消费已读取的未打印尾数：UPDATE isPrinted = 1（软删除，保留历史行便于追溯）。
	// 前提：odd_lot 的 (woId, pkgType, isPrinted) 唯一键已改为普通索引，
	// 否则同包类型下次打印时 0->1 更新会撞旧唯一键（线上曾报 Duplicate entry）。
	bool consumeOddLot(const OddLotDbConn& conn, const std::string& woId, const std::string& printPkgType);
};

class OddLotServiceFac
{
public:
	OddLotServiceFac()
	{
		IocContainer::RegisterSimple<OddLotService>();
	}
};

#pragma once
#include <string>
#include <memory>

#include <functional>
#include <map>

#include "Struct/GenLabelData.h"
#include "Registry.hpp"

class IItemGen
{
public:
	IItemGen()
	    : _fnMapper{
	          {"CustomerId", std::bind(&IItemGen::CustomerId, this)},
	          {"WoId", std::bind(&IItemGen::WoId, this)},
	          {"PackageType", std::bind(&IItemGen::PackageType, this)},
	          {"Sn", std::bind(&IItemGen::Sn, this)},
	          {"UdePn", std::bind(&IItemGen::UdePn, this)},
	          {"CustomerPn", std::bind(&IItemGen::CustomerPn, this)},
	          {"DateCode", std::bind(&IItemGen::DateCode, this)},
	          {"CustomerPo", std::bind(&IItemGen::CustomerPo, this)},
	          {"Spec", std::bind(&IItemGen::Spec, this)},
	          {"VendorCode", std::bind(&IItemGen::VendorCode, this)},
	          {"Qty", std::bind(&IItemGen::Qty, this)},
	          {"Prod", std::bind(&IItemGen::Prod, this)},
	          {"Remark", std::bind(&IItemGen::Remark, this)},
	          {"Coo", std::bind(&IItemGen::Coo, this)},
	          {"Lot", std::bind(&IItemGen::Lot, this)},
	          {"ShipTo", std::bind(&IItemGen::ShipTo, this)},
	      }
	{
	}
	virtual ~IItemGen() = default;

	// 生成标签
	virtual std::string genItem(GenLabelData& genLabelData, const std::string& itemCate) = 0;

protected:
	virtual std::string CustomerId() { return ""; }
	virtual std::string WoId() { return ""; }
	virtual std::string PackageType() { return ""; }
	virtual std::string Sn() { return ""; }
	virtual std::string UdePn() { return ""; }
	virtual std::string CustomerPn() { return ""; }
	virtual std::string DateCode() { return ""; }
	virtual std::string CustomerPo() { return ""; }
	virtual std::string Spec() { return ""; }
	virtual std::string VendorCode() { return ""; }
	virtual std::string Qty() { return ""; }
	virtual std::string Prod() { return ""; }
	virtual std::string Remark() { return ""; }
	virtual std::string Coo() { return ""; }
	virtual std::string Lot() { return ""; }
	virtual std::string ShipTo() { return ""; }

protected:
	// 标签项名称 -> 对应虚函数；未实现的标签项在 genItem 里报错
	Registry<std::string, std::function<std::string()>> _fnMapper;
};

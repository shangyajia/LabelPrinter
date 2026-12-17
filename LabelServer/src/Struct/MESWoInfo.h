#pragma once
#include <string>
#include <vector>

#include "dbng.hpp"

struct PackageType
{
	std::string pkgType;  // 包装类型
	std::string Pn;       // 包装料号
	std::string ParentPn; // 上阶料号
	std::string Desc;     // 描述
	int Qty = 0;          // 包装数量
	std::string Unit;     // 包装单位

	bool operator==(const std::string& pkgType_) const { return pkgType == pkgType_; }

	bool isEmpty() const { return Pn.empty(); }

	bool isPackage() const { return !pkgType.empty(); }
};

REFLECTION(PackageType, Pn, ParentPn, Desc, Qty, Unit)

struct MESWoInfo
{
	std::string OriLineId;     // 成本組別
	std::string LineId;        // 線別
	std::string WoId;          // 工單號
	std::string UdePn;         // UDE 料號
	std::string WoQty;         // 工单数量
	std::string CustomerPo;    // 客户PO
	std::string CustomerId;    // 客戶代碼
	std::string CustomerGroup; // 客户群组

	std::string ShipDate;   // 預計出貨日
	std::string CustomerPn; // 客户料号
	std::string DateCode;   // 喷码DateCode

	std::vector<PackageType> PackageTypes; // 包装数量

	std::string custCode() const
	{
		if (!CustomerGroup.empty())
			return CustomerGroup;

		return CustomerId;
	}
};

REFLECTION(MESWoInfo, OriLineId, LineId, WoId, UdePn, WoQty, CustomerPo, CustomerId, ShipDate, CustomerPn, DateCode,
           PackageTypes)
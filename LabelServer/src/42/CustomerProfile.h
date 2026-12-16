#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "PkgType.h"

class IDateCode;
class ILot;
class ISn;

/// @brief 一个包装方式的策略配置。
///  空槽 = 该槽用标准策略：Lot = LotYYYYMMDD、SN = SupplierCodeYYMM36。
struct PkgStrategies
{
	PkgType pkg{};
	std::function<std::unique_ptr<ILot>()> makeLot; // 空 = LotYYYYMMDD
	std::function<std::unique_ptr<ISn>()>  makeSn;  // 空 = SupplierCodeYYMM36
};

/// @brief 一个客户的配置：按包装方式逐条列出，一条 = 一个包装方式。
///
/// 粒度是"客户 × 包装方式"：LargeBox / Reel / SmallBox / SoftTray / Tray /
/// VacuumPack 各占一条，都能独立指定 Lot / SN 策略，不存在"某一类包装共用
/// 一份配置"的隐含规则（原先的 makeProfile 只让真空包装能单独配置）。
/// 列表里没有列出的包装方式 = 该客户不支持，genLabel 报"未实现的包装类型:X"。
using CustomerProfile = std::vector<PkgStrategies>;

/// @brief 按客户 ID 查配置；未配置的客户返回 nullptr。
const CustomerProfile* FindCustomerProfile(std::string_view customerId);

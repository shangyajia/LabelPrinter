#pragma once

#include <optional>
#include <string>
#include <string_view>

#pragma execution_character_set("utf-8")

/// @brief 包装类型。
///
/// 配置期（CustomerProfile 表里声明客户支持的包装类型）使用枚举，拼错即编译失败；
/// 只在 MES/DB 的边界上转字符串（toStr / toPkgType）。
/// 原先各处直接写 "LargeBox" 等字面量作键，拼错不会报错，
/// 只会静默创建一个永远匹配不上的策略包。
enum class PkgType
{
	LargeBox,
	SmallBox,
	Reel,
	Tray,
	SoftTray,
	VacuumPack,
	PEBag,
};

namespace detail
{
/// 枚举 -> 英文串 -> 中文名 的唯一映射表，避免三处并行映射漏改。
struct PkgTypeInfo
{
	PkgType type;
	const char* en;
	const char* zh;
};

inline constexpr PkgTypeInfo kPkgTypeInfos[] = {
    {PkgType::LargeBox, "LargeBox", "大箱"},   {PkgType::SmallBox, "SmallBox", "小箱"},
    {PkgType::Reel, "Reel", "卷盘"},           {PkgType::Tray, "Tray", "硬Tray"},
    {PkgType::SoftTray, "SoftTray", "软Tray"}, {PkgType::VacuumPack, "VacuumPack", "真空包装"},
    {PkgType::PEBag, "PEBag", "防水袋"},
};
} // namespace detail

inline const char* toStr(PkgType pkg)
{
	for (const auto& info : detail::kPkgTypeInfos)
		if (info.type == pkg)
			return info.en;
	return "";
}

/// 字符串 -> 枚举；未知类型返回 std::nullopt（调用方报"未实现的包装类型:X"）
inline std::optional<PkgType> toPkgType(std::string_view name)
{
	for (const auto& info : detail::kPkgTypeInfos)
		if (name == info.en)
			return info.type;
	return std::nullopt;
}

/// 英文字符串 -> 中文字符串
inline const char* toZH(std::string_view name)
{
	for (const auto& info : detail::kPkgTypeInfos)
		if (name == info.en)
			return info.zh;
	return "";
}

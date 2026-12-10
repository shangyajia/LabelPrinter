#pragma once

#include <optional>
#include <string>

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

inline const char* toStr(PkgType pkg)
{
	switch (pkg)
	{
	case PkgType::LargeBox:		return "LargeBox";
	case PkgType::SmallBox:		return "SmallBox";
	case PkgType::Reel:			return "Reel";
	case PkgType::Tray:			return "Tray";
	case PkgType::SoftTray:		return "SoftTray";
	case PkgType::VacuumPack:	return "VacuumPack";
	case PkgType::PEBag:		return "PEBag";
	}
	return "";
}

/// 字符串 -> 枚举；未知类型返回 std::nullopt（调用方报"未实现的包装类型:X"）
inline std::optional<PkgType> toPkgType(const std::string& name)
{
	if (name == "LargeBox")		return PkgType::LargeBox;
	if (name == "SmallBox")		return PkgType::SmallBox;
	if (name == "Reel")			return PkgType::Reel;
	if (name == "Tray")			return PkgType::Tray;
	if (name == "SoftTray")		return PkgType::SoftTray;
	if (name == "VacuumPack")	return PkgType::VacuumPack;
	if (name == "PEBag")		return PkgType::PEBag;
	return std::nullopt;
}


/// 英文字符串 -> 中文字符串
inline const char* toZH(const std::string& name)
{
	if (name == "LargeBox")		return "大箱";
	if (name == "SmallBox")		return "小箱";
	if (name == "Reel")			return "卷盘";
	if (name == "Tray")			return "硬Tray";
	if (name == "SoftTray")		return "软Tray";
	if (name == "VacuumPack")	return "真空包装";
	if (name == "PEBag")		return "防水袋";
	return "";
}
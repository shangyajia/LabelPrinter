#pragma once
#include <string>

/// @brief 序列递增计算接口（不同进制）。
///
/// Base10Calc / Base36Calc 等实现该接口，被 SequenceBase 的 _calcMapper 按进制注册。
class IBaseCalc
{
public:
	IBaseCalc() = default;
	virtual ~IBaseCalc() = default;

	/// @brief 对当前序列号 +1（定长，溢出抛异常）。
	virtual std::string sequenceInc(const std::string& startSeq) = 0;
};

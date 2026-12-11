#pragma once
#include "IBaseCalc.h"

#include <stdexcept>
#include <string>

/// @brief 任意基数的序列递增公共实现（模板方法）。
///
/// 派生类只提供字符表（"0123456789" / "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"），
/// 本类负责：空串校验、逐字符合法性校验、从尾向头 carry 循环、溢出抛异常。
/// 新增 Base62 等只需提供新字符表即可。
class CommonBaseCalc : public IBaseCalc
{
public:
	/// @param digits 字符表，长度即基数（10 / 36 / ...）
	explicit CommonBaseCalc(std::string digits)
		: _digits(std::move(digits))
	{
	}

	std::string sequenceInc(const std::string& startSeq) override
	{
		if (startSeq.empty())
			throw std::runtime_error("序列号为空，无法递增");

		std::string result = startSeq;
		const int base = static_cast<int>(_digits.size());

		// 先整体校验，遇非法字符直接抛异常。
		// 静默"跳过非法字符继续递增"会把误配置的序列无声污染。
		for (const char c : result)
		{
			if (_digitValue(c) < 0)
				throw std::runtime_error("序列号含非法字符: " + startSeq);
		}

		// 从末尾开始逐位加 1（模拟手算进位）
		int carry = 1;
		for (int i = static_cast<int>(result.size()) - 1; i >= 0 && carry; --i)
		{
			const int val = _digitValue(result[i]) + carry;
			result[i] = _digits[val % base];
			carry = val / base;
		}

		// 最高位仍有进位说明已溢出（定长序列号不允许扩位）。
		if (carry)
			throw std::runtime_error("序列号已溢出（位数固定），请检查 serial_no 当前值: " + startSeq);

		return result;
	}

protected:
	/// 字符 -> 数值；非法返回 -1。字符表按顺序索引，大小写不敏感（与原 Base36Calc 行为一致）。
	int _digitValue(char c) const
	{
		// 统一转大写做比对（字符表本身全大写）
		const char upper = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c;
		for (int i = 0; i < static_cast<int>(_digits.size()); ++i)
		{
			if (_digits[i] == upper)
				return i;
		}
		return -1;
	}

	std::string _digits;
};

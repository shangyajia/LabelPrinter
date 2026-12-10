#include "Base36Calc.h"
#include <stdexcept>
#include <cctype>

std::string Base36Calc::sequenceInc(const std::string& startSeq)
{
	if (startSeq.empty())
		throw std::runtime_error("序列号为空，无法递增");

	std::string sn = startSeq;

	
	for (std::size_t i = 0; i < sn.size(); ++i)
	{
		const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(sn[i])));
		if (!((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z')))
			throw std::runtime_error("序列号含非 36 进制字符: " + startSeq	);
	}

	int carry = 1;
	for (int i = static_cast<int>(sn.size()) - 1; i >= 0 && carry; --i)
	{
		const char ch = static_cast<char>(std::toupper(static_cast<unsigned char>(sn[i])));
		int val = (ch >= '0' && ch <= '9') ? (ch - '0') : (ch - 'A' + 10);
		val += carry;
		carry = val / 36;
		val %= 36;
		sn[i] = val < 10 ? ('0' + val) : ('A' + val - 10);
	}
	// 最高位仍进位 = 已溢出（"ZZZZZZ" -> 7 位）。序列号定长，扩位会写坏库里的值
	if (carry)
		throw std::runtime_error("序列号已溢出（位数固定），请检查 serial_no 当前值: " + startSeq);

	return sn;
}

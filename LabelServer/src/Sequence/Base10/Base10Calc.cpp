#include "Base10Calc.h"
#include <stdexcept>
#include <cctype>

std::string Base10Calc::sequenceInc(const std::string& startSeq)
{
	if (startSeq.empty())
		throw std::runtime_error("序列号为空，无法递增");

	std::string result = startSeq;

	// 与 Base36Calc 一致：先整体校验，遇非法字符直接抛异常。
	// 静默"跳过非数字继续递增"会把误配置的序列无声污染，且带前缀的串
	// 溢出进位时插入位置也不对（如 S999 -> 1S000）。
	for (const char c : result)
	{
		if (!std::isdigit(static_cast<unsigned char>(c)))
			throw std::runtime_error("序列号含非 10 进制字符: " + startSeq);
	}

	// 从末尾开始逐位加 1（模拟手算进位）
	int i = static_cast<int>(result.size()) - 1;
	int carry = 1;

	while (i >= 0 && carry > 0)
	{
		const int digit = result[i] - '0' + carry;
		result[i] = static_cast<char>('0' + digit % 10);
		carry = digit / 10;
		--i;
	}

	// 最高位仍有进位说明已溢出（如 "999" -> "1000"）。
	// 序列号是定长的，直接补位会让写回库的 SN 长度变化、后续解析全部错位，必须报错。
	if (carry > 0)
		throw std::runtime_error("序列号已溢出（位数固定），请检查 serial_no 当前值: " + startSeq);

	return result;
}

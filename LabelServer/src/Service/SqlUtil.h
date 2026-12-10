#pragma once

// MySQL 字符串字面量转义，仅用于手工拼接的 UPDATE/DELETE WHERE；SET 值走 prepared statement 绑定，无需转义。
// 警告：勿用 ormpp 的 update(t)（本版本 get_conflict_keys() 有解析 bug，会把带前导空格的第二个冲突键清成空列名，
// 生成 ``=? 的 WHERE 导致 MySQL 报 Unknown column ''）。更新统一用 update_s<&T::field>(t, "col=" + sqlutil::quote(val))。
// 局限：假定 sql_mode 不含 NO_BACKSLASH_ESCAPES（本项目仅转义 ASCII 标识符，风险可控）。

#include <string>
#include <string_view>

namespace sqlutil
{
	/// 仅含安全字符时无需转义（客户代码/料号/流水号均属此类）。
	inline bool isPlainIdentifier(std::string_view s)
	{
		if (s.empty() || s.size() > 128) return false;

		for (const char c : s)
		{
			const bool ok = (c >= '0' && c <= '9')
				|| (c >= 'a' && c <= 'z')
				|| (c >= 'A' && c <= 'Z')
				|| c == '-' || c == '_' || c == '.' || c == '/';
			if (!ok) return false;
		}
		return true;
	}

	inline std::string quote(std::string_view s)
	{
		std::string out;
		out.reserve(s.size() + 8);
		out += '\'';

		for (const char c : s)
		{
			switch (c)
			{
			case '\'': out += "''"; break;		// 两种 sql_mode 下都成立
			case '\\': out += "\\\\"; break;
			case '\0': out += "\\0"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\x1a': out += "\\Z"; break;	// SUB：部分客户端会当作 EOF
			default:   out += c;   break;
			}
		}

		out += '\'';
		return out;
	}
}

#pragma once

// SQL 标识符白名单校验，用于手工拼接 WHERE 前拦截危险字符（引号/反斜杠/分号等）。
// 更新统一用 update_s<&T::field>(t, "col='" + 已通过 isPlainIdentifier 的值 + "'")。
// 注意：勿用 ormpp 的 update(t)（本版本 get_conflict_keys() 有解析 bug，会把带前导空格的
// 第二个冲突键清成空列名，生成 ``=? 的 WHERE 导致 MySQL 报 Unknown column ''）。

#include <string_view>

namespace sqlutil
{
/// 仅含安全字符时无需转义（客户代码/料号/流水号均属此类），含其它字符直接拒绝执行。
inline bool isPlainIdentifier(std::string_view s)
{
	if (s.empty() || s.size() > 128)
		return false;

	for (const char c : s)
	{
		const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' ||
		                c == '_' || c == '.' || c == '/';
		if (!ok)
			return false;
	}
	return true;
}
} // namespace sqlutil

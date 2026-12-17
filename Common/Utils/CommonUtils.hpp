#pragma once

#include <string>

namespace CommonUtils
{
inline void replace(std::string& source, const std::string& oldVal, const std::string& newVal)
{
	int oldPos = 0;
	int start = source.find(oldVal, oldPos);
	while (start != -1)
	{
		source.replace(start, oldVal.size(), newVal);

		oldPos = start + newVal.size();

		start = source.find(oldVal, oldPos);
	}
}
} // namespace CommonUtils

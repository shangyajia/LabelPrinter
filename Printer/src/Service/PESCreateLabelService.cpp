#include "PESCreateLabelService.h"

#pragma execution_character_set("utf-8")

std::vector<PESCreateLabel> PESCreateLabelService::getUnprintedLabel(const std::vector<LineLabel_t>& labels)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return std::vector<PESCreateLabel>();

	std::vector<PESCreateLabel> result;
	for (const auto& l : labels)
	{
		auto vec = conn->query_s<PESCreateLabel>("where lineId = ? and pn = ? and packageType = ? and isPrinted = 0", l.lineId, l.pn, l.pkgType);
		result.insert(result.end(), vec.begin(), vec.end());
	}
	return result;
}

bool PESCreateLabelService::updateLabelPrinted(int id)
{
	ConnectionGuard<dbng<mysql>> guard;
	auto conn = guard.getConnection();
	if (nullptr == conn) return false;

	// id 是整型，这里显式转成 long long 再拼，避免任何形式的隐式转换意外
	const long long labelId = static_cast<long long>(id);
	const std::string sql = std::format("update label_pes_create set isPrinted = 1 where id = {}", labelId);

	return conn->execute(sql);
}
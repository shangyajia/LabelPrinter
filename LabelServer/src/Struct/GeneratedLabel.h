#pragma once

#include <string>

#include "dbng.hpp"

struct GeneratedLabel
{
	std::string customerCode;
	std::string udePn;
	std::string pkgType;
	std::string pkgTypes;
	std::string nextPkgType;
	int batchQty = 0;
	int labelQty = 0;
	std::string printUserId;
	std::string label;
};

REFLECTION_WITH_NAME(GeneratedLabel, "generated_label", customerCode, udePn, pkgType, pkgTypes, nextPkgType, batchQty,
                     labelQty, printUserId, label)

/// 进度查询专用轻量投影：不含 label 大字段。ormpp 对 std::string 结果列固定绑定 64KB 缓冲，
/// label 超 64KB 时 mysql_stmt_fetch 返回 101(截断)，query_s 会静默丢弃整行、结果集变空。
/// 进度判断只需元数据，绝不能把 label 查回。
struct GeneratedLabelProgress
{
	std::string customerCode;
	std::string udePn;
	std::string pkgType;
	std::string pkgTypes;
	std::string nextPkgType;
	int batchQty = 0;
	int labelQty = 0;
	std::string printUserId;
};

REFLECTION_WITH_NAME(GeneratedLabelProgress, "generated_label", customerCode, udePn, pkgType, pkgTypes, nextPkgType,
                     batchQty, labelQty, printUserId)
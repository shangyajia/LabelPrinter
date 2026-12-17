#pragma once
#include <string>
#include "mysql.hpp"
#include "dbng.hpp"
using namespace ormpp;

/// @brief 序列号生成接口：流水号(SnGen)与批号(LotGen)实现。
///
/// 公共流程（init 读取起始序列号、sequenceInc 逐张递增、updateSequence 末尾写回）
/// 已收归 SequenceBase 模板方法，本接口只定义契约。
class ISequence
{
public:
	ISequence() = default;
	virtual ~ISequence() = default;

	/// @brief 初始化：从数据库读取当前周期的起始序列号（FOR UPDATE 行锁）。
	/// @param conn      事务连接（外层 LabelGenService 已开启事务）
	/// @param customerCode 客户代码
	/// @param pkgType 包装类型
	/// @param udePn     料号（可能是 ALL 兜底行）
	/// @param prodDate  生产日期（用于计算 Y/M/D 周期键）
	/// @param seqInitRule 初始规则（SELF=每张从 1 开始）
	virtual bool init(std::shared_ptr<dbng<mysql>> conn, const std::string& customerCode, const std::string& pkgType,
	                  const std::string& udePn, const std::string& prodDate, const std::string& seqInitRule) = 0;

	/// @brief 获取起始序列号（init 后调用）。
	virtual std::string getSequence() = 0;

	/// @brief 逐张递增（定长，溢出抛异常）。
	virtual std::string sequenceInc(const std::string& seq) = 0;

	/// @brief 获取最近一次错误信息。
	virtual std::string getLastErr() = 0;

	/// @brief 写回最终序列号到数据库。
	virtual bool updateSequence(std::shared_ptr<dbng<mysql>> conn, const std::string& seq) = 0;
};

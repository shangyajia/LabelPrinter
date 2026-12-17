#pragma once
#include <stdexcept>
#include <memory>
#include <string>

#include "Struct/GenLabelData.h"

class ISn
{
public:
	ISn() = default;
	virtual ~ISn() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;

protected:
	/// 懒加载流水号生成器：首次需要序列时初始化 SnGen。
	///
	/// 确定性 Sn 策略（如 SupplierCodeYYMMDD）不调用本方法，避免对未配置
	/// sn_base/sn_update_rule 的客户做无意义查库甚至误报错误。
	/// 初始化失败时抛 std::runtime_error，由 genLabel 的统一 catch 接住。
	static void ensureSnGen(GenLabelData* pGenData);

	// 加在客户代码
	static void ensureSupplier(GenLabelData* pGenData);
};

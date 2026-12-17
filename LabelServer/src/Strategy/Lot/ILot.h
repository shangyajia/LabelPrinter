#pragma once
#include <stdexcept>
#include <memory>
#include <string>

#include "Struct/GenLabelData.h"

class ILot
{
public:
	ILot() = default;
	virtual ~ILot() = default;

	virtual std::string gen(GenLabelData* pGenData) = 0;

protected:
	/// 懒加载批号生成器：首次需要序列时初始化 LotGen。
	///
	/// 确定性 Lot 策略（如 LotYYMMDD/LotYYYYMMDD）不调用本方法，避免对未配置
	/// lot_base/lot_update_rule 的客户做无意义查库甚至误报错误。
	/// 初始化失败时抛 std::runtime_error，由 genLabel 的统一 catch 接住。
	static void ensureLotGen(GenLabelData* pGenData, const std::string& seqInitRule = "");
};

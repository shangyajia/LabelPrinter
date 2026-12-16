#pragma once
#include "IItemGen.h"

#include "Strategy/StrategyBundle.h"


/// @brief 42 体系标签项生成基类：按 itemCate 分发到对应策略。
///
/// 原先 8 个纯虚 override（Sn/CustomerPn/Qty/UdePn/DateCode/Lot/CustomerPo/Prod）
/// 函数体都是一行 `_bundle->xxxPtr->gen(_pGenLabelData)`，样板重复。
/// 现在在构造时把这些 itemCate 直接绑定到策略调用，不再需要 override 虚函数。
class Cust42ItemGenBase :public IItemGen
{
public:
	Cust42ItemGenBase(std::shared_ptr<StrategyBundle> bundle);
	~Cust42ItemGenBase() override = default;

	std::string genItem(GenLabelData& genLabelData, const std::string& itemCate) override;

protected:
	GenLabelData* _pGenLabelData = nullptr;
	std::shared_ptr<StrategyBundle> _bundle;
};

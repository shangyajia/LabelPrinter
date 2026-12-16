#include "Cust42ItemGenBase.h"
#include <stdexcept>

Cust42ItemGenBase::Cust42ItemGenBase(std::shared_ptr<StrategyBundle> bundle)
	:_bundle(std::move(bundle))
{
	// 8 个策略型标签项直接绑定到 _bundle 对应 ptr，替代原来 8 个 override 虚函数。
	// _pGenLabelData 在 genItem() 里设置，lambda 用 this 捕获，运行时取最新值。
	_fnMapper.set("Sn",          [this]() { return _bundle->snPtr->gen(_pGenLabelData); });
	_fnMapper.set("CustomerPn",   [this]() { return _bundle->customerPnPtr->gen(_pGenLabelData); });
	_fnMapper.set("Qty",          [this]() { return _bundle->qtyPtr->gen(_pGenLabelData); });
	_fnMapper.set("UdePn",        [this]() { return _bundle->udePtr->gen(_pGenLabelData); });
	_fnMapper.set("DateCode",     [this]() { return _bundle->dateCodePtr->gen(_pGenLabelData); });
	_fnMapper.set("Lot",          [this]() { return _bundle->lotPtr->gen(_pGenLabelData); });
	_fnMapper.set("CustomerPo",    [this]() { return _bundle->customerPoPtr->gen(_pGenLabelData); });
	_fnMapper.set("Prod",    [this]() { return _bundle->prodDatePtr->gen(_pGenLabelData); });
}

std::string Cust42ItemGenBase::genItem(GenLabelData& genLabelData, const std::string& itemCate)
{
	_pGenLabelData = &genLabelData;
	const auto* itemFac = _fnMapper.find(itemCate);
	if (nullptr == itemFac)
	{
		throw std::runtime_error(itemCate + " 标签未实现");
	}
	return (*itemFac)();
}

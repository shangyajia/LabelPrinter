#include "Cust42ItemGenBase.h"
#include <stdexcept>

Cust42ItemGenBase::Cust42ItemGenBase(std::shared_ptr<StrategyBundle> bundle)
	:_bundle(std::move(bundle))
{
}

Cust42ItemGenBase::~Cust42ItemGenBase()
{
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


std::string Cust42ItemGenBase::Sn()
{
	return _bundle->snPtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::CustomerPn()
{
	return _bundle->customerPnPtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::Qty()
{	
	return _bundle->qtyPtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::UdePn()
{
	return _bundle->udePtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::DateCode()
{
	return _bundle->dateCodePtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::Lot()
{	
	return _bundle->lotPtr->gen(_pGenLabelData);
}

std::string Cust42ItemGenBase::CustomerPo()
{
	return _bundle->customerPoPtr->gen(_pGenLabelData);
}
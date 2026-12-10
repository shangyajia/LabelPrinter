#pragma once
#include "IItemGen.h"

#include "Strategy/StrategyBundle.h"


class Cust42ItemGenBase :public  IItemGen
{
public:
	Cust42ItemGenBase(std::shared_ptr<StrategyBundle> bundle);
	virtual ~Cust42ItemGenBase();
	
	std::string genItem(GenLabelData& genLabelData, const std::string& itemCate) override;

protected:
	virtual std::string Sn()  override;
	virtual std::string CustomerPn() override;
	virtual std::string Qty() override;
	virtual std::string UdePn() override;
	virtual std::string DateCode() override;
	virtual std::string Lot() override;
	virtual std::string CustomerPo() override;

protected:
	GenLabelData* _pGenLabelData = nullptr;

	std::shared_ptr<StrategyBundle> _bundle;
};

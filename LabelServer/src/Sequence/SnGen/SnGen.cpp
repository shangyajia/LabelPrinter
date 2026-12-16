#include "SnGen.h"
#include "IOC/IOC.hpp"
#include "Service/SnUpdateRuleService.h"
#include "Service/SerialNoService.h"
#include "Service/SnBaseService.h"
#include "Const.h"

std::string SnGen::queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn)
{
    return IocContainer::Obj<SnUpdateRuleService>()->getSnUpdateRule(conn, _customerCode);
}

SequenceBase::SeqBaseInfo SnGen::queryBase(const std::shared_ptr<dbng<mysql>>& conn)
{
    const auto snBase = IocContainer::Obj<SnBaseService>()->getSnBase(conn, _customerCode);
    return SeqBaseInfo{ snBase.base, snBase.snLength };
}

SequenceBase::SeqRecord SnGen::querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn)
{
    if (SEQ_INIT_SELF == _seqInitRule) return SeqRecord{ std::string(_seqLength, '0'), udePn, "" };

    auto srv = IocContainer::Obj<SerialNoService>();
    const auto ret = srv->getSerialNo(conn, _customerCode, udePn, _updateTime, _cycleKey);
    if (ret.empty())
    {
        std::string pn = srv->serialNoPnIsALL(conn, _customerCode) ? std::string(ALL) : udePn;
        return SeqRecord{ std::string(_seqLength, '0'), pn, "" };
    }

    return SeqRecord{ ret[0].sn, ret[0].udePn, "" };
}


bool SnGen::saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq)
{
    SerialNo serialNo;
    serialNo.customerCode = _customerCode;
    serialNo.udePn = _udePn;
    serialNo.cycleRule = _updateTime;
    serialNo.cycleKey = _cycleKey;
    serialNo.sn = seq;
    serialNo.updateAt = nowMs();

    return IocContainer::Obj<SerialNoService>()->insertSerialNo(conn, serialNo);
}

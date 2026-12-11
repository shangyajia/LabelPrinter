#include "LotGen.h"
#include "IOC/IOC.hpp"
#include "Service/LotUpdateRuleService.h"
#include "Service/LotNoService.h"
#include "Service/LotBaseService.h"

std::string LotGen::queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn)
{
    return IocContainer::Obj<LotUpdateRuleService>()->getLotUpdateRule(conn, _customerCode);
}

int LotGen::queryBase(const std::shared_ptr<dbng<mysql>>& conn)
{
    const auto& lotBase = IocContainer::Obj<LotBaseService>()->getLotBase(conn, _customerCode);
    _seqLength = lotBase.lotLength;
    return lotBase.base;
}

SequenceBase::SeqRecord LotGen::querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn)
{
    auto srv = IocContainer::Obj<LotNoService>();
    const auto& ret = srv->getLotNo(conn, _customerCode, udePn, _updateTime, _cycleKey);
    if (ret.empty())
    {
        std::string pn = srv->lotNoPnIsALL(conn, _customerCode) ? "ALL" : udePn;
        return SeqRecord{ std::string(_seqLength, '0'), pn };
    }

    return SeqRecord{ret[0].lot, ret[0].udePn};
}

bool LotGen::saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq)
{
    LotNo lotNo;
    lotNo.customerCode = _customerCode;
    lotNo.udePn = _udePn;
    lotNo.cycleRule = _updateTime;
    lotNo.cycleKey = _cycleKey;
    lotNo.lot = seq;
    lotNo.updateAt = nowMs();

    return IocContainer::Obj<LotNoService>()->insertLotNo(conn, lotNo);
}

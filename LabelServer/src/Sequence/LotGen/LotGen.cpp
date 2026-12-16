#include "LotGen.h"
#include "IOC/IOC.hpp"
#include "Service/LotUpdateRuleService.h"
#include "Service/LotNoService.h"
#include "Service/LotBaseService.h"

std::string LotGen::queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn)
{
    return IocContainer::Obj<LotUpdateRuleService>()->getLotUpdateRule(conn, _customerCode);
}

SequenceBase::SeqBaseInfo LotGen::queryBase(const std::shared_ptr<dbng<mysql>>& conn)
{
    const auto lotBase = IocContainer::Obj<LotBaseService>()->getLotBase(conn, _customerCode);
    return SeqBaseInfo{ lotBase.base, lotBase.lotLength };
}

SequenceBase::SeqRecord LotGen::querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn)
{
    if (SEQ_INIT_SELF == _seqInitRule) return SeqRecord{ std::string(_seqLength, '0'), udePn, "" };

    auto srv = IocContainer::Obj<LotNoService>();
    const auto ret = srv->getLotNo(conn, _customerCode, udePn, _pkgType, _updateTime, _cycleKey);
    if (ret.empty())
    {
        std::string pn = srv->lotNoPnIsALL(conn, _customerCode) ? std::string(ALL) : udePn;
        std::string pkgType = srv->lotNoPkgTypeIsALL(conn, _customerCode) ? std::string(ALL) : _pkgType;
        return SeqRecord{ std::string(_seqLength, '0'), pn, pkgType };
    }

    return SeqRecord{ ret[0].lot, ret[0].udePn, ret[0].pkgType };
}

bool LotGen::saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq)
{
    LotNo lotNo;
    lotNo.customerCode = _customerCode;
    lotNo.udePn = _udePn;
    lotNo.pkgType = _pkgType;
    lotNo.cycleRule = _updateTime;
    lotNo.cycleKey = _cycleKey;
    lotNo.lot = seq;
    lotNo.updateAt = nowMs();

    return IocContainer::Obj<LotNoService>()->insertLotNo(conn, lotNo);
}

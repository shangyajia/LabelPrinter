#include "SnGen.h"
#include "IOC/IOC.hpp"
#include "Service/SnUpdateRuleService.h"
#include "Service/SerialNoService.h"
#include "Service/SnBaseService.h"
#include <QDateTime>

std::string SnGen::queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn)
{
    return IocContainer::Obj<SnUpdateRuleService>()->getSnUpdateRule(conn, _customerCode);
}

int SnGen::queryBase(const std::shared_ptr<dbng<mysql>>& conn)
{
    const auto& snBase = IocContainer::Obj<SnBaseService>()->getSnBase(conn, _customerCode);
	_seqLength = snBase.snLength;
    return snBase.base;
}

std::optional<SequenceBase::SeqRecord> SnGen::querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn)
{
    if ("SELF" == _seqInitRule) return std::nullopt;
   
    auto srv = IocContainer::Obj<SerialNoService>();
    const auto& ret = srv->getSerialNo(conn, _customerCode, udePn, _updateTime, _cycleKey);
    if (ret.empty()) return std::nullopt;

    return SeqRecord{ret[0].sn, ret[0].udePn};
}


bool SnGen::saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq)
{
    SerialNo serialNo;
    serialNo.customerCode = _customerCode;
    serialNo.udePn = _udePn;
    serialNo.cycleRule = _updateTime;
    serialNo.cycleKey = _cycleKey;
    serialNo.sn = seq;
    // INSERT 兜底时 timestamp 列插空串在严格模式报错，显式填当前时间；
    // 走 UPDATE 时该值不参与 SET，行内 updateAt 仍由 ON UPDATE CURRENT_TIMESTAMP 刷新。
    serialNo.updateAt = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toStdString();

    return IocContainer::Obj<SerialNoService>()->insertSerialNo(conn, serialNo);
}

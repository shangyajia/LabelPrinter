#pragma once

#include "Sequence/SequenceBase.h"

// 生成流水号：公共流程在 SequenceBase，这里只提供流水号专属的数据表/文案
class SnGen : public SequenceBase
{
protected:
    std::string name() const override { return "流水号"; }

    std::string queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn) override;
    SequenceBase::SeqBaseInfo queryBase(const std::shared_ptr<dbng<mysql>>& conn) override;
    SequenceBase::SeqRecord querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn) override;

    bool saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq) override;
};

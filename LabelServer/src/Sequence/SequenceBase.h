#pragma once

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>

#include <QDate>

#include "Registry.hpp"
#include "Sequence/IBaseCalc.h"
#include "Sequence/ISequence.h"
#include "Sequence/Base10/Base10Calc.h"
#include "Sequence/Base36/Base36Calc.h"

/// 流水号(SnGen)/批号(LotGen)的公共骨架：两者流程一致，用模板方法模式只实现一份，
/// 差异（数据表/结构体/文案）由派生类钩子提供。header-only。
class SequenceBase : public ISequence
{
public:
    SequenceBase()
        : _calcMapper{
            {36, []() { return std::make_unique<Base36Calc>(); }},
            {10, []() { return std::make_unique<Base10Calc>(); }},
        }
    {}
    ~SequenceBase() override = default;

    // —— ISequence 公共实现（模板方法）——
    bool init(std::shared_ptr<dbng<mysql>> conn,
                     const std::string& customerCode,
                     const std::string& udePn,
                     const std::string& prodDate,
                     const std::string& seqInitRule) override
    {
        _customerCode = customerCode;
        _prodDate = prodDate;
        _seqInitRule = seqInitRule;

        if (!_validateUpdateTime(conn)) return false;
        if (!_validateBase(conn)) return false;

        // find 未命中返回 nullptr，避免 operator[] 插入空 function 抛异常
        const auto* calcFac = _calcMapper.find(_base);
        if (nullptr == calcFac)
        {
            _err = name() + "进制 " + std::to_string(_base) + " 未实现";
            return false;
        }
        _calcPtr = (*calcFac)();

        return _getStartSequence(conn, udePn);
    }

    std::string getSequence() override { return _startSeq; }

    std::string sequenceInc(const std::string& seq) override
    {
        return _calcPtr->sequenceInc(seq);
    }

    bool updateSequence(std::shared_ptr<dbng<mysql>> conn, const std::string& seq) override
    {
        if (!saveSequence(conn, seq))
        {
            _err = "更新" + name() + "失败";
            return false;
        }
        return true;
    }

    std::string getLastErr() override { return _err; }

    /// 屏蔽 SerialNo/LotNo 结构差异的一条记录。
    struct SeqRecord
    {
        std::string seq;    // sn 或 lot
        std::string udePn;
    };

protected:
    // ——差异钩子，由 SnGen / LotGen 实现——
    virtual std::string name() const = 0;                                         // "流水号" / "批号"
    virtual std::string queryUpdateRule(const std::shared_ptr<dbng<mysql>>& conn) = 0;
    virtual int queryBase(const std::shared_ptr<dbng<mysql>>& conn) = 0;
    virtual std::optional<SeqRecord> querySeq(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn) = 0;
    virtual bool saveSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& seq) = 0;

    // 共享状态：派生类钩子读取上下文用
    std::string _customerCode;
    std::string _prodDate;
    std::string _cycleKey;
    std::string _updateTime;   // 更新规则 Y/M/D
    std::string _startSeq;
    std::string _udePn;        // 实际命中行的料号，可能是 ALL
    std::string _seqInitRule;  // 初始规则 
    int _base = 0;
	int _seqLength = 0;
    std::unique_ptr<IBaseCalc> _calcPtr;
    std::string _err;

private:
    /// 周期键（Y=年/M=月/D=天）。Sn/Lot 一致，收归此处。
    static const Registry<std::string, std::function<std::string(const std::string&)>>& cycleKeys()
    {
        static const Registry<std::string, std::function<std::string(const std::string&)>> regs{
            { "Y", [](const std::string& date) {
                return QDate::fromString(QString::fromStdString(date), "yyyy-MM-dd")
                    .toString("yyyy").toStdString();
            } },
            { "M", [](const std::string& date) {
                return QDate::fromString(QString::fromStdString(date), "yyyy-MM-dd")
                    .toString("yyyyMM").toStdString();
            } },
            { "D", [](const std::string& date) {
                return QDate::fromString(QString::fromStdString(date), "yyyy-MM-dd")
                    .toString("yyyyMMdd").toStdString();
            } },
        };
        return regs;
    }

    bool _validateUpdateTime(const std::shared_ptr<dbng<mysql>>& conn)
    {
        _updateTime = queryUpdateRule(conn);
        if (_updateTime.empty())
        {
            _err = _customerCode + " " + name() + "更新规则未维护";
            return false;
        }
        return true;
    }

    bool _validateBase(const std::shared_ptr<dbng<mysql>>& conn)
    {
        _base = queryBase(conn);
        if (0 == _base)
        {
            _err = _customerCode + " " + name() + "进制未维护";
            return false;
        }
        return true;
    }

    bool _getStartSequence(const std::shared_ptr<dbng<mysql>>& conn, const std::string& udePn)
    {
        const auto* cycleKeysPtr = cycleKeys().find(_updateTime);
        if (nullptr == cycleKeysPtr)
        {
            _err = name() + "更新规则: " + _updateTime + " 未实现," + udePn;
            return false;
        }

        _cycleKey = (*cycleKeysPtr)(_prodDate);
        if (_cycleKey.empty())
        {
            _err = "生产日期非法，无法计算" + name() + "周期键:" + _prodDate;
            return false;
        }

        // querySeq 内部带 FOR UPDATE，行锁同事务内完成
        const auto ret = querySeq(conn, udePn);
        if (!ret.has_value())
        {
            if (0 == _seqLength)
            {
                _err = "未配置" + name() + ":" + _customerCode + "," + udePn + "," + _updateTime;
                return false;
            }
            _startSeq = std::string(_seqLength, '0');
            _udePn = udePn;   // 新周期首打：具体料号，由 insert 兜底建行
        }
        else
        {
            _startSeq = ret->seq;
            _udePn = ret->udePn;   // 可能是 ALL 兜底行，写回时更新同一行
        }

        return true;
    }

    // 进制计算工厂注册（Sn/Lot 完全一致）
    Registry<int, std::function<std::unique_ptr<IBaseCalc>()>> _calcMapper;
};

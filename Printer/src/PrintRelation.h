#pragma once
#include <QVector>
#include <QHash>
#include <QDebug>
#include "PrintItem.h"

/**
 * @brief 打印项目之间的引用关系图（源项目 -> 引用它的项目）。
 *
 * 唯一事实来源是 SubStr::relationalId（sub.relationalId == X 表示"我引用 X"），
 * 本类只是这份事实在内存里的只读投影：不落盘、不跨批次缓存、不带脏标志。
 * 模板改动（增删项目、改关联、改 id）后重新 build() 一次即可，
 * 因为 build() 是 O(N+E)，十几项的项目耗时在纳秒级。
 *
 * 用法（打印一批标签）：
 *   DepGraph deps;
 *   deps.build();
 *   for (...) { if (item->updateDataFrmSource(obj, err)) deps.seed(item->getId()); }
 *   deps.propagate();
 *
 * 传播规则：只有写进去的值与目标子串的现有值不同，才继续往下推。
 * 由此得到三个性质：
 *   - 链多深都能走到底（层序推进，与 getPrintItems() 的顺序无关）；
 *   - 环不会死循环（值收敛后自然停止，另加 kMaxRounds 兜底）；
 *   - 没有受影响的项一次都不重算，二维码也不会重复编码。
 */
class DepGraph
{
public:
	struct Edge
	{
		int to;    // 引用方（下游）在 _item 中的下标
		int sub;   // 值要写入引用方的第几条子串
	};

	static constexpr int kMaxRounds = 32;   // 兜底：正常模板 1~3 轮收敛

public:
	void build();
	void seed(int id);
	void seedAll();
	void propagate();

	bool isEmpty() const { return _item.isEmpty(); }

private:
	QVector<PrintItem*>       _item;      // 下标 -> 项目
	QVector<QVector<Edge>>    _out;       // 源下标 -> 下游边
	QHash<int, int>           _index;     // id -> 下标
	QVector<int>              _seeds;     // 本轮起点（内容已变）
	QVector<char>             _seedMark;  // 种子去重
};

inline void DepGraph::build()
{
	_item.clear();
	_out.clear();
	_index.clear();
	_seeds.clear();

	for (PrintItem* item : PrintItem::getPrintItems())
	{
		_index.insert(item->getId(), _item.size());
		_item.push_back(item);
	}

	_out.resize(_item.size());
	_seedMark = QVector<char>(_item.size(), 0);

	for (int i = 0; i < _item.size(); ++i)
	{
		PrintItemData* data = _item.at(i)->getPrintItemData();
		if (!data)
			continue;

		for (int s = 0; s < data->subStr.size(); ++s)
		{
			const int src = data->subStr.at(s).relationalId;

			if (src <= 0)                     continue;   // 未关联
			if (src == data->id)              continue;   // 自引用

			const auto it = _index.constFind(src);
			if (it == _index.constEnd())      continue;   // 悬空引用：模板里已无此 id

			_out[it.value()].push_back({ i, s });
		}
	}
}

inline void DepGraph::seed(int id)
{
	const auto it = _index.constFind(id);
	if (it == _index.constEnd())
		return;

	const int idx = it.value();
	if (_seedMark.at(idx))
		return;

	_seedMark[idx] = 1;
	_seeds.push_back(idx);
}

inline void DepGraph::seedAll()
{
	for (int i = 0; i < _item.size(); ++i)
		seed(_item.at(i)->getId());
}

inline void DepGraph::propagate()
{
	if (_item.isEmpty() || _seeds.isEmpty())
		return;

	// 种子自身的内容已经变过，先按新内容重绘一次
	for (int idx : _seeds)
		_item.at(idx)->updateContent();

	QVector<int> cur = _seeds;
	QVector<int> next;
	QVector<int> stamp(_item.size(), -1);   // 同一层里一个项目只入队一次

	for (int round = 0; !cur.isEmpty() && round < kMaxRounds; ++round)
	{
		next.clear();

		for (int idx : cur)
		{
			PrintItem* src = _item.at(idx);
			const QString val = src->getContent();

			for (const Edge& e : _out.at(idx))
			{
				PrintItem* dst = _item.at(e.to);
				PrintItemData* dstData = dst ? dst->getPrintItemData() : nullptr;
				if (nullptr == dstData)                continue;
				if (e.sub < 0 || e.sub >= dstData->subStr.size()) continue;	// 边与数据不同步时别越界

				SubStr& sub = dstData->subStr[e.sub];

				if (sub.content == val)
					continue;                  // 值没变：剪枝，环也在这里收敛

				sub.content = val;

				const QString before = dst->getContent();
				dst->updateBarcodeAndDisplayContent();
				if (dst->getContent() == before)
					continue;                  // 聚合结果没变，下游不必动

				if (stamp.at(e.to) == round)
					continue;

				stamp[e.to] = round;
				next.push_back(e.to);
			}
		}

		for (int idx : next)
			_item.at(idx)->updateContent();

		cur.swap(next);
	}

	if (!cur.isEmpty())
		qWarning("DepGraph: 关联传播 %d 轮仍未收敛，模板可能存在环", kMaxRounds);

	_seeds.clear();
	_seedMark.fill(0);
}

#pragma once

#include "PrintItem.h"

/**
 * @brief 纯文本元素。只继承 PrintItem 一条 QGraphicsItem 链。
 *        （原来还继承 QGraphicsSimpleTextItem，一个对象里有两个 QGraphicsItem 子对象，
 *         setText 的那份从未加入场景，属于死数据。）
 */
class PrintTextItem :public PrintItem
{
public:
	explicit PrintTextItem(QGraphicsItem* parent = nullptr);
	~PrintTextItem();

public:
	virtual QRectF boundingRect() const override;
	virtual void updateContent() override;

protected:
	void _paintContent(QPainter* painter) override;

private:
	void  getPixmap(QPainter& painter) override;
	void  _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;
};

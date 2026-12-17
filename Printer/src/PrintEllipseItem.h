#pragma once

#include "PrintItem.h"

/**
 * @brief 椭圆/圆元素。只继承 PrintItem 一条 QGraphicsItem 链。
 *        原实现在 paint() 里调 QGraphicsEllipseItem::setRect()，等于在绘制中改几何
 *        （Qt 明令禁止，会触发 prepareGeometryChange 递归），现已改为直接用数据矩形绘制。
 */
class PrintEllipseItem : public PrintItem
{
public:
	explicit PrintEllipseItem(QGraphicsItem* parent = nullptr);
	~PrintEllipseItem() {}

public:
	QRectF boundingRect() const override;
	void updateContent() override;
	void setRect(const QRectF& rect) override;

protected:
	void _paintContent(QPainter* painter) override;

private:
	/// @param printUnits true 时 rect/线宽都是打印点（打印路径），false 时是设计像素（屏幕）
	void _paint(QPainter* painter, const QRectF& rect = QRectF(), bool printUnits = false);

protected:
	void resizing() override;
	void getPixmap(QPainter& painter) override;
	void _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;
};

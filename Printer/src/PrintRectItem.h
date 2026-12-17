#pragma once

#include "PrintItem.h"

/**
 * @brief 矩形元素。只继承 PrintItem 一条 QGraphicsItem 链。
 *
 * 原实现把"内缩 3px 后的矩形"写回 QGraphicsRectItem::rect()，打印又按这个内缩矩形出图，
 * 结果每边比模板小 3px（300dpi 下约 0.8mm）。现在统一以 PrintItemData::boundingRect 为准，
 * boundingRect() 才做 3px 外扩（给选中手柄留位置）。
 */
class PrintRectItem : public PrintItem
{
public:
	explicit PrintRectItem(QGraphicsItem* parent = nullptr);
	~PrintRectItem() {}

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
	void moving() override;
	void getPixmap(QPainter& painter) override;
	void _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;
};

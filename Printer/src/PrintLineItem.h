#pragma once

#include <QLineF>
#include "PrintItem.h"

/**
 * @brief 直线元素。只继承 PrintItem 一条 QGraphicsItem 链。
 *
 * 原实现在 paint() 里每帧 setLine()（绘制中改几何，Qt 明令禁止）并每帧重建 8 个
 * 手柄矩形（其中 6 个是空矩形）。现在线段由 updateContent() 维护、手柄也只在
 * 尺寸变化时重建一次。
 */
class PrintLineItem : public PrintItem
{
public:
	explicit PrintLineItem(QGraphicsItem* parent = nullptr);
	~PrintLineItem() {}

public:
	void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;
	QRectF boundingRect() const override;
	void updateContent() override;
	void setRect(const QRectF& rect) override; // 拖拽过程中同步线段，保证实时预览

	/// @brief 线条本来就允许退化：0 高=水平线、0 宽=垂直线，不受最小尺寸约束
	QSizeF minSize() const override { return QSizeF(); }

protected:
	void _paintContent(QPainter* painter) override;
	void resizing() override;
	void getPixmap(QPainter& painter) override;
	void _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;

private:
	/// @brief 用数据矩形刷新线段与两个手柄位置（左上/右下）
	void _syncLine();

	QLineF _line;
};

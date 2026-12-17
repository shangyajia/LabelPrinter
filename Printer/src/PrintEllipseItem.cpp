#include "PrintEllipseItem.h"
#include <QPainter>

PrintEllipseItem::PrintEllipseItem(QGraphicsItem* parent) : PrintItem(ItemCate::CIRCLE, parent) {}

void PrintEllipseItem::_paintContent(QPainter* painter)
{
	_paint(painter);
}

void PrintEllipseItem::_paint(QPainter* painter, const QRectF& rect, bool printUnits)
{
	// 只在绘制里用数据矩形，不再回写 QGraphicsEllipseItem::setRect()（那是绘制中改几何）
	const QRectF target = rect.isNull() ? _printItemDataPtr->boundingRect : rect;

	// 线宽存的是打印点，屏幕上绘制前换算成设计像素，纸面与屏幕才一致
	const int w = _printItemDataPtr->content.toInt();
	const double penWidth = printUnits ? double(qMax(1, w)) : double(qMax(1, qRound(_dotsToDesignPx(w > 1 ? w : 1))));

	painter->save();
	QPen pen;
	pen.setWidthF(penWidth);
	pen.setColor(Qt::black);
	painter->setPen(pen);
	painter->drawEllipse(target);
	painter->restore();
}

QRectF PrintEllipseItem::boundingRect() const
{
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintEllipseItem::setRect(const QRectF& rect)
{
	PrintItem::setRect(rect);
	updateContent();
}

void PrintEllipseItem::updateContent()
{
	PrintItem::updateContent();
}

void PrintEllipseItem::resizing()
{
	updateContent();
}

void PrintEllipseItem::getPixmap(QPainter& painter)
{
	painter.save();
	rotatePainter(&painter);
	_paint(&painter);
	painter.restore();
}

void PrintEllipseItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	// boundingRect 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QRectF rect = _printItemDataPtr->boundingRect;

	const QRectF target(rect.left() * xRate, rect.top() * yRate, rect.width() * xRate, rect.height() * yRate);

	painter.save();
	rotatePainter(&painter);
	_paint(&painter, target, true);
	painter.restore();
}

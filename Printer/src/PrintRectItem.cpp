#include "PrintRectItem.h"
#include <QPainter>

PrintRectItem::PrintRectItem(QGraphicsItem* parent) : PrintItem(ItemCate::RECT, parent) {}

void PrintRectItem::_paintContent(QPainter* painter)
{
	_paint(painter);
}

void PrintRectItem::_paint(QPainter* painter, const QRectF& rect, bool printUnits)
{
	// 线宽 / 圆角半径存在 subStr 里：subStr[0] = 线宽(dot)，subStr[1] = 圆角(dot)
	int w = 0;
	int round = 0;
	if (!_printItemDataPtr->subStr.isEmpty())
	{
		w = _printItemDataPtr->subStr[0].content.toInt();
	}
	if (_printItemDataPtr->subStr.size() >= 2)
	{
		round = _printItemDataPtr->subStr[1].content.toInt();
	}

	const QRectF target = rect.isNull() ? _printItemDataPtr->boundingRect : rect;

	// 线宽/圆角存的是打印点，屏幕上绘制前换算成设计像素，纸面与屏幕才一致
	const auto toPx = [printUnits](double v) { return printUnits ? v : PrintItem::_dotsToDesignPx(v); };

	painter->save();
	QPen pen;
	pen.setWidth(qMax(1, qRound(toPx(w > 1 ? w : 1))));
	pen.setColor(Qt::black);
	painter->setPen(pen);
	painter->drawRoundedRect(target, toPx(round), toPx(round));
	painter->restore();
}

QRectF PrintRectItem::boundingRect() const
{
	// 3px 外扩是给选中手柄画的，不参与打印
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintRectItem::setRect(const QRectF& rect)
{
	PrintItem::setRect(rect);
	updateContent();
}

void PrintRectItem::updateContent()
{
	PrintItem::updateContent();
}

void PrintRectItem::moving()
{
	updateContent();
}

void PrintRectItem::resizing()
{
	updateContent();
}

void PrintRectItem::getPixmap(QPainter& painter)
{
	painter.save();
	rotatePainter(&painter);
	_paint(&painter);
	painter.restore();
}

void PrintRectItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	// boundingRect 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QRectF rect = _printItemDataPtr->boundingRect;

	painter.save();
	rotatePainter(&painter);
	_paint(&painter, QRectF(rect.left() * xRate, rect.top() * yRate, rect.width() * xRate, rect.height() * yRate),
	       true);
	painter.restore();
}

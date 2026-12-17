#include "PrintLineItem.h"
#include <QPainter>

PrintLineItem::PrintLineItem(QGraphicsItem* parent) : PrintItem(ItemCate::LINE, parent) {}

void PrintLineItem::_paintContent(QPainter* painter)
{
	// 由 paint() 完全覆盖，不需要模板方法
}

void PrintLineItem::_syncLine()
{
	const QRectF rect = _printItemDataPtr->boundingRect;
	_line = QLineF(rect.topLeft(), rect.bottomRight());

	// 手柄只留左上(0)、右下(4)两个，其余位置放空矩形占位，
	// 保持 _stretchDir 的下标含义与基类一致
	const QPointF offset(_cursorSize.width() / 2, _cursorSize.height() / 2);

	_cursorRects.clear();
	_cursorRects.push_back(QRectF(rect.topLeft() - offset, _cursorSize)); // 0
	for (int i = 1; i < 4; ++i)
		_cursorRects.push_back(QRectF());                                     // 1~3
	_cursorRects.push_back(QRectF(rect.bottomRight() - offset, _cursorSize)); // 4
	for (int i = 5; i < 8; ++i)
		_cursorRects.push_back(QRectF()); // 5~7
}

void PrintLineItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
	Q_UNUSED(option);
	Q_UNUSED(widget);

	painter->save();
	QPen pen;
	// 线宽存的是打印点（dot），屏幕上要换算成设计像素，否则粗细是纸面的 3.125 倍
	const int w = qMax(1, qRound(_dotsToDesignPx(_printItemDataPtr->content.toInt())));
	pen.setWidth(w);
	pen.setColor(Qt::black);
	painter->setPen(pen);
	painter->drawLine(_line);
	painter->restore();

	if (PrintItem::isSelected())
	{
		painter->save();
		painter->setPen(_selectedPen);
		painter->setBrush(_cursorBrush);
		painter->drawRects(_cursorRects); // 空矩形不产生输出
		painter->restore();
	}
}

QRectF PrintLineItem::boundingRect() const
{
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintLineItem::setRect(const QRectF& rect)
{
	PrintItem::setRect(rect);
	_syncLine();
}

void PrintLineItem::updateContent()
{
	_syncLine();
}

void PrintLineItem::resizing()
{
	updateContent();
}

void PrintLineItem::getPixmap(QPainter& painter)
{
	painter.save();
	QPen pen;
	const int w = qMax(1, qRound(_dotsToDesignPx(_printItemDataPtr->content.toInt())));
	pen.setWidth(w);
	pen.setColor(Qt::black);
	painter.setPen(pen);
	painter.drawLine(_line);
	painter.restore();
}

void PrintLineItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	if (_line.isNull())
		return;

	// _line 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QLineF line = _line;

	const qreal x1 = line.x1() * xRate;
	const qreal y1 = line.y1() * yRate;
	const qreal x2 = line.x2() * xRate;
	const qreal y2 = line.y2() * yRate;

	painter.save();
	QPen pen;
	int w = _printItemDataPtr->content.toInt();
	pen.setWidth(w > 1 ? w : 1);
	pen.setColor(Qt::black);
	painter.setPen(pen);
	painter.drawLine(QLineF(x1, y1, x2, y2));
	painter.restore();
}

#include "PrintTextItem.h"
#include <QPainter>
#include <QDebug>

PrintTextItem::PrintTextItem(QGraphicsItem* parent) : PrintItem(ItemCate::TXT, parent) {}

PrintTextItem::~PrintTextItem() {}

void PrintTextItem::_paintContent(QPainter* painter)
{
	painter->setFont(_printItemDataPtr->txtDisplay.font);
	painter->drawText(_printItemDataPtr->boundingRect, _printItemDataPtr->txtDisplay.alignment,
	                  _printItemDataPtr->txtDisplay.content);
}

QRectF PrintTextItem::boundingRect() const
{
	// 和其他元素一致：外扩 _cursorSize/2 给选中手柄留位置，否则手柄被裁掉
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintTextItem::updateContent()
{
	// 文字框宽度是派生值（按内容 + 字体现算），不是用户设定值：
	// 历史模板里存的 width 是旧版按 zoom 缩过的失效值，若原样保留会出现
	// "文字框超出纸张右边"（换算库里 657 个 TXT 有 51 个越界）。
	// 所以这里始终按当前字体重新撑开，_keepStoredGeometry 不适用于 TXT
	QSize sz = getTxtSize(_printItemDataPtr->txtDisplay.font);

	QRectF rect(_printItemDataPtr->boundingRect.topLeft(),
	            QPointF(_printItemDataPtr->boundingRect.left() + sz.width(),
	                    _printItemDataPtr->boundingRect.top() + sz.height()));

	setRect(rect);

	PrintItem::updateContent();
}

void PrintTextItem::getPixmap(QPainter& painter)
{
	painter.save();
	rotatePainter(&painter);
	_paintContent(&painter);
	painter.restore();
}

void PrintTextItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	// boundingRect 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QRectF textRect = _printItemDataPtr->boundingRect;
	const QRectF printRect(textRect.left() * xRate, textRect.top() * yRate, textRect.width() * xRate,
	                       textRect.height() * yRate);

	painter.save();
	rotatePainter(&painter);

	// 不用 drawText(rect, ...)：首字 leftBearing / 尾字 rightBearing 可能超出
	// 设计 rect（TrueType hinting 设备相关），300dpi 下就是 0.2mm 级别——首尾字被裁。
	// drawPrintText 会度量实际 ink bounds 后正确定位，完全避开 rect 裁剪。
	drawPrintText(painter, toPrintFont(_printItemDataPtr->txtDisplay.font, yRate), printRect,
	              _printItemDataPtr->txtDisplay.alignment, _printItemDataPtr->txtDisplay.content);

	painter.restore();
}

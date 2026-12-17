#include "PrintImageItem.h"
#include <QPainter>
#include <QDebug>
#include <QPixmap>
#include <QApplication>
#include <QScreen>

PrintImageItem::PrintImageItem(ItemCate cate, QGraphicsItem* parent)
    : PrintItem(cate, parent), _bPaintTxt(false), _textHeight(0)
{
}

void PrintImageItem::setDisplayPixmap(const QPixmap& pixmap)
{
	prepareGeometryChange();
	_displayPixmap = pixmap;
	update();
}

/// @brief 按文字位置（上/下）切出"图形区"和"文字区"，屏幕与打印共用同一份切分，
///        否则预览里文字带 vOffset、打印时却不带，两者对不上。
void PrintImageItem::_contentAndTextRects(const QRectF& rect, QRectF& contentRect, QRectF& textRect) const
{
	contentRect = rect;
	textRect = rect;

	if (!_bPaintTxt || _printItemDataPtr->txtDisplay.txtPos == TextPos::NUL)
	{
		return;
	}

	const qreal offset = _printItemDataPtr->txtDisplay.vOffsetPixel;

	if (_printItemDataPtr->txtDisplay.txtPos == TextPos::Top)
	{
		contentRect.setTop(rect.top() + _textHeight);
		textRect.setBottom(rect.top() + _textHeight + offset);
	}
	else if (_printItemDataPtr->txtDisplay.txtPos == TextPos::Bottom)
	{
		contentRect.setBottom(rect.bottom() - _textHeight - offset);
		textRect.setTop(contentRect.bottom());
	}
}

void PrintImageItem::_paintContent(QPainter* painter)
{
	_paint(painter);
}

void PrintImageItem::_paint(QPainter* painter)
{
	if (_displayPixmap.isNull())
		return;

	const QRectF full = _printItemDataPtr->boundingRect;

	QRectF contentRect;
	QRectF textRect;
	_contentAndTextRects(full, contentRect, textRect);

	if (_hasOwnText())
	{
		painter->setFont(_printItemDataPtr->txtDisplay.font);
		painter->drawText(textRect, _printItemDataPtr->txtDisplay.alignment, _printItemDataPtr->txtDisplay.content);
	}

	painter->drawPixmap(contentRect, _displayPixmap, QRectF(_displayPixmap.rect()));
}

QRectF PrintImageItem::boundingRect() const
{
	// 直接由数据算，不依赖 _rect 是否已同步：加载模板时 setPrintItemData 只改数据、
	// 不调 setRect，用 _rect 会拿到空矩形导致元素不可见
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintImageItem::updateContent()
{
	QPixmap base = _generateCode(_printItemDataPtr->boundingRect.height());

	if (base.isNull() || base.width() <= 0 || base.height() <= 0)
	{
		// 编码失败（内容为空/过长）时必须清掉旧图，否则会把上一份旧条码原样打出去
		_basePixmap = QPixmap();
		setDisplayPixmap(QPixmap());
		PrintItem::updateContent();
		return;
	}

	_basePixmap = base;

	// 模块吸附：显示尺寸取基图（1 模块 = 1 像素）的整数倍，
	// 屏幕上看到的条空比例与打印出来的一致。
	// 注意：屏幕像素 ≈ 0.264mm ≈ 10mil，吸附会把小于 10mil 的模块顶到 ~10mil，
	// 这是"X 选 7 保存后重开变 10"的来源——打印比例另由 printPixmap 保证。
	const QSize display = snapDisplaySize(base, _printItemDataPtr->boundingRect);

	// 加载模板 / 撤销重做时几何以数据为准：条码高度会因 int 截断掉 1px、
	// 元素宽高也不该被这里改写
	if (!_keepStoredGeometry)
	{
		QRectF rect = _printItemDataPtr->boundingRect;
		rect.setWidth(display.width());
		rect.setBottom(rect.top() + display.height() +
		               (_bPaintTxt && _printItemDataPtr->txtDisplay.txtPos != TextPos::NUL ? _textHeight : 0));

		setRect(rect);
	}

	// 显示位图保持基图原尺寸（条码是每模块 2 像素），不要在这里缩放到元素宽度：
	// 缩放会把相邻模块采样成一团灰，而 QGraphicsView 又会把这个位图按视图 zoom
	// 再放大一次，两次重采样之后条码在屏幕上就糊了。
	// drawPixmap 本身会把位图拉伸到元素矩形，只留一次采样，且条码在典型 zoom 下
	// 接近 1:1，条空才能看清。
	setDisplayPixmap(base);

	PrintItem::updateContent();
}

QPixmap PrintImageItem::printPixmap(double rectW, double rectH, double xRate, double yRate)
{
	Q_UNUSED(rectW);
	Q_UNUSED(rectH);
	Q_UNUSED(xRate);
	Q_UNUSED(yRate);
	return _displayPixmap;
}

QSize PrintImageItem::snapDisplaySize(const QPixmap& base, const QRectF& rect)
{
	Q_UNUSED(rect);
	return base.size();
}

void PrintImageItem::resizing()
{
	// 只有用户拖拽改尺寸才把宽/边长吸附到"整数打印点/模块"。
	// 改内容（MES 每条记录都会刷新条码内容）同样会走到 updateContent()，若在那里也吸附，
	// 模块数一变就按 floor 把宽度往下削，批量打印时条码会一次比一次窄，能削到设计的一半。
	_snapGeometryOnUpdate = true;
	updateContent();
	_snapGeometryOnUpdate = false;
}

void PrintImageItem::getPixmap(QPainter& painter)
{
	painter.save();
	rotatePainter(&painter);
	_paint(&painter);
	painter.restore();
}

void PrintImageItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	if (_displayPixmap.isNull())
		return;

	// boundingRect 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QRectF full = _printItemDataPtr->boundingRect;

	QRectF contentRect;
	QRectF textRect;
	_contentAndTextRects(full, contentRect, textRect);

	painter.save();
	rotatePainter(&painter);

	if (_hasOwnText())
	{
		painter.setFont(toPrintFont(_printItemDataPtr->txtDisplay.font, yRate));
		drawPrintText(painter, toPrintFont(_printItemDataPtr->txtDisplay.font, yRate),
		              QRectF(textRect.left() * xRate, textRect.top() * yRate, textRect.width() * xRate,
		                     textRect.height() * yRate),
		              _printItemDataPtr->txtDisplay.alignment, _printItemDataPtr->txtDisplay.content);
	}

	// 打印位图由 printPixmap 决定尺寸（条码/QR 是整数倍模块），按原尺寸放置。
	// 不再拉伸到设计矩形——非整数拉伸会把模块比例再度打乱，正是部分扫码枪
	// 读不出条码的直接原因。
	QPixmap pm = printPixmap(contentRect.width(), contentRect.height(), xRate, yRate);
	painter.drawPixmap(QPointF(contentRect.left() * xRate, contentRect.top() * yRate), pm);
	painter.restore();
}

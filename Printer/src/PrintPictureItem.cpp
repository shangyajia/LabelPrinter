#include "PrintPictureItem.h"

#include <QPainter>
#include <QFileInfo>
#include <QDebug>

PrintPictureItem::PrintPictureItem(QGraphicsItem* parent) : PrintItem(ItemCate::IMG, parent) {}

void PrintPictureItem::_paintContent(QPainter* painter)
{
	_paint(painter);
}

void PrintPictureItem::_paint(QPainter* painter)
{
	if (_pixmap.isNull())
		return;
	QRect rect = _printItemDataPtr->boundingRect.toRect();
	painter->drawPixmap(rect, _pixmap);
}

QRectF PrintPictureItem::boundingRect() const
{
	// 和其他元素一致：外扩 _cursorSize/2 给选中手柄留位置，否则手柄被裁掉
	return _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                _cursorSize.width() / 2, _cursorSize.height() / 2);
}

void PrintPictureItem::updateContent()
{
	const QString path = _printItemDataPtr->content;

	// 拖动/缩放每次松手都会来这里：路径没变就直接用缓存，不再重复解码
	if (path != _cachedPath || _pixmap.isNull())
	{
		_cachedPath = path;
		_pixmap = QPixmap(path);

		if (_pixmap.isNull() && !path.isEmpty())
		{
			qWarning("图片元素加载失败：%s", qPrintable(QFileInfo(path).absoluteFilePath()));
		}
	}

	PrintItem::updateContent();
}

void PrintPictureItem::resizing()
{
	updateContent();
}

void PrintPictureItem::getPixmap(QPainter& painter)
{
	painter.save();
	rotatePainter(&painter);
	_paint(&painter);
	painter.restore();
}

void PrintPictureItem::_drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	if (_pixmap.isNull())
		return;

	// boundingRect 已是设计像素，直接乘 rate 换打印点，无需先除 zoom
	const QRectF rect = _printItemDataPtr->boundingRect;

	painter.save();
	rotatePainter(&painter);
	painter.drawPixmap(
	    QRectF(rect.left() * xRate, rect.top() * yRate, rect.width() * xRate, rect.height() * yRate).toRect(), _pixmap);
	painter.restore();
}

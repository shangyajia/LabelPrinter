#pragma once

#include <QPixmap>
#include "PrintItem.h"

/**
 * @brief 图片元素。只继承 PrintItem 一条 QGraphicsItem 链
 *        （原来还继承 QGraphicsPixmapItem，会出现两个 QGraphicsItem 子对象）。
 */
class PrintPictureItem :public PrintItem
{
public:
	explicit PrintPictureItem(QGraphicsItem* parent = nullptr);
	~PrintPictureItem() {}

public:
	QRectF boundingRect() const override;
	void updateContent() override;

protected:
	void _paintContent(QPainter* painter) override;

protected:
	void resizing() override;
	void getPixmap(QPainter& painter) override;
	void _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;
private:
	void _paint(QPainter* painter);

	QPixmap _pixmap;        // 当前显示的图片
	QString _cachedPath;    // _pixmap 对应的文件路径，避免每次拖动都重新解码
};

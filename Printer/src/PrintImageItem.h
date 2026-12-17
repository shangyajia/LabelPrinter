#pragma once

#include <QPixmap>
#include "qzint.h"

#include "PrintItem.h"

/**
 * @brief 条码/二维码基类。
 *
 * 注意：只继承 PrintItem 一条 QGraphicsItem 继承链（PrintItem 已经是
 * QAbstractGraphicsShapeItem）。早先这里还额外继承了 QGraphicsPixmapItem，
 * 一个对象里因此存在**两个** QGraphicsItem 子对象：加入场景的是 A，
 * setFlags()/prepareGeometryChange() 可能作用在 B 上，几何缓存与选中状态都不可靠，
 * 父对象析构时还可能被重复释放。
 */
class PrintImageItem : public PrintItem
{
public:
	PrintImageItem(ItemCate cate, QGraphicsItem* parent = nullptr);
	virtual ~PrintImageItem() {}

public:
	virtual QRectF boundingRect() const override;
	virtual void updateContent() override;

	/// @brief 打印时按打印分辨率重新生成位图。
	///        条码/QR 从基图（1 模块 = 1 像素）按整数倍模块放大，保证条空比例
	///        在打印机分辨率下不失真；默认实现直接返回当前位图。
	/// @param rectW/rectH 元素在设计像素下的宽高
	/// @param xRate/yRate 打印点 / 设计像素 的比例
	virtual QPixmap printPixmap(double rectW, double rectH, double xRate, double yRate);

protected:
	virtual void _paintContent(QPainter* painter) override;

	/// @brief 屏幕绘制（也用于 getPixmap 导出）。子类可覆盖（QR 需要正方形内容区）。
	virtual void _paint(QPainter* painter);

	virtual QPixmap _generateCode(float height) = 0;

	/// @brief 把基图吸附到整数模块倍数，返回显示尺寸。
	///        条码只吸附宽度（高度独立），QR 宽高等比吸附。
	///        默认实现不吸附（原尺寸）。
	virtual QSize snapDisplaySize(const QPixmap& base, const QRectF& rect);

	/// @brief 设置屏幕显示用的位图（替代原 QGraphicsPixmapItem::setPixmap）
	void setDisplayPixmap(const QPixmap& pixmap);
	const QPixmap& displayPixmap() const { return _displayPixmap; }

	void resizing() override;
	void getPixmap(QPainter& painter) override;
	void _drawItem2Painter(QPainter& painter, double xRate, double yRate) override;

private:
	/// @brief 是否由图元自己绘制文字（条码下方/上方的人眼可读文本）
	bool _hasOwnText() const { return _bPaintTxt && _printItemDataPtr->txtDisplay.txtPos != TextPos::NUL; }

	/// @brief 按文字位置切分"图形区"与"文字区"；屏幕绘制与打印共用，保证两者一致。
	void _contentAndTextRects(const QRectF& rect, QRectF& contentRect, QRectF& textRect) const;

protected:
	bool _bPaintTxt; // 自绘文字
	int _textHeight; // 文字高度
	Zint::QZint _zint;
	QPixmap _basePixmap;    // 1 模块 = 1 像素的基图，打印时由 printPixmap 重新整数倍放大
	QPixmap _displayPixmap; // 按显示尺寸缩放后的位图（1 模块 = 1 场景像素）
};

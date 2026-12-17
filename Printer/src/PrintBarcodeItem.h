#pragma once

#include "PrintImageItem.h"

class PrintBarcodeItem : public PrintImageItem
{
public:
	PrintBarcodeItem(ItemCate cate, QGraphicsItem* parent = nullptr);
	~PrintBarcodeItem() {}

public:
	/// @brief 打印时按打印机分辨率重新生成：每个模块 = 整数个打印点，
	///        条空比例在打印机原生分辨率下完全一致（G-3106 = 300dpi），不再依赖屏幕位图拉伸
	QPixmap printPixmap(double rectW, double rectH, double xRate, double yRate) override;

protected:
	QPixmap _generateCode(float height) override;
	QSize snapDisplaySize(const QPixmap& base, const QRectF& rect) override;

private:
	// 一批打印里同一元素的模块数与目标尺寸不变，缩放结果只算一次
	qint64 _printCacheKey = 0;
	int _printCacheDpm = 0;
	int _printCacheHeight = 0;
	QPixmap _printCache;
};

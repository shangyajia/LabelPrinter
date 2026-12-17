#pragma once

#include "PrintImageItem.h"

class PrintQRItem : public PrintImageItem
{
public:
	PrintQRItem(QGraphicsItem* parent = nullptr);
	~PrintQRItem() {}

public:
	/// @brief 打印时按打印机分辨率重新生成：每个模块 = 整数个打印点
	QPixmap printPixmap(double rectW, double rectH, double xRate, double yRate) override;

	/// @brief 按给定属性计算 QR 基图总模块数（不含静区，zint 默认口径），不依赖任何 item 实例。
	///        供属性对话框按目标 X 尺寸反算元素边长；编码失败返回 0。
	static int designModuleCount(const PrintItemData& data);

protected:
	virtual void updateContent() override;
	QPixmap _generateCode(float height) override;
	QSize snapDisplaySize(const QPixmap& base, const QRectF& rect) override;

private:
	// 一批打印里同一元素的模块数与目标边长不变，缩放结果只算一次
	qint64 _printCacheKey = 0;
	int _printCacheSide = 0;
	QPixmap _printCache;
};

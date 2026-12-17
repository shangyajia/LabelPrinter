#include "PrintQRItem.h"
#include <zint.h>
#include <QPainter>
#include <QDebug>
#include <cmath>

/// zint 的基图是"每模块 2 像素"（实测：21 模块 → 42px），模块数不能拿 base.width()
/// 直接当模块数，否则二维码尺寸会算成两倍。统一的基图口径见 PrintItem::_baseModules()。

PrintQRItem::PrintQRItem(QGraphicsItem* parent) : PrintImageItem(ItemCate::QR, parent) {}

QPixmap PrintQRItem::_generateCode(float height)
{
	_zint.setSymbol(BARCODE_QRCODE);

	// 注意：本 zint 版本中 QR 的 ECC 纠错级别是 option_1，option_2 是"固定版本号"。
	// QZint::setSecurityLevel() 是遗留接口，映射到 option_2 —— 传 H(4) 会把版本
	// 锁死为 4（33×33 模块），内容一长就报
	// "Error 569: Input too long for selected symbol size"。
	// 因此用 setOption1() 设 ECC 级别（1=L 2=M 3=Q 4=H），option_2 保持 0 = 版本自动。
	_zint.setOption1(static_cast<int>(_printItemDataPtr->qrSecurityLevel));
	_zint.setInputMode(static_cast<int>(_printItemDataPtr->qrInputMode));
	_zint.setText(_printItemDataPtr->content);

	// 基图：每模块 2 像素的正方形（zint 实测口径，见 modulesOf）。
	// 原来 render() 到任意尺寸的矩形，模块宽度 = 元素尺寸/模块数，非整数，
	// 模块边长在 2~3 像素间交替，低端扫码枪常读不出。显示尺寸由 snapDisplaySize()
	// 吸附到整数模块倍数，打印尺寸由 printPixmap() 按整数打印点/模块放大。
	QPixmap base = _zint.getBarCodePixmap(0); // 传 0 → 高度取 zint 自身模高，正方形
	if (base.isNull())
	{
		qWarning("二维码编码失败：%s（内容=\"%s\"）", qPrintable(_zint.lastError()),
		         qPrintable(_printItemDataPtr->content));
	}
	return base;
}

int PrintQRItem::designModuleCount(const PrintItemData& data)
{
	Zint::QZint z;
	z.setSymbol(BARCODE_QRCODE);
	// ECC 级别走 option_1（setSecurityLevel 会误设 option_2=固定版本号，见 _generateCode 注释）
	z.setOption1(static_cast<int>(data.qrSecurityLevel));
	z.setInputMode(static_cast<int>(data.qrInputMode));
	z.setText(data.content);

	const QPixmap base = z.getBarCodePixmap(0);
	return base.isNull() ? 0 : _baseModules(base, z.encodedWidth());
}

QSize PrintQRItem::snapDisplaySize(const QPixmap& base, const QRectF& rect)
{
	// 只有用户拖拽改尺寸才吸附：内容变化（MES 每条记录都会改内容）不能改元素边长，
	// 否则模块数一变就按 floor 往下削，打印出来会比设计小
	if (!_snapGeometryOnUpdate)
	{
		const int side = qMax(1, qMin(qRound(rect.width()), qRound(rect.height())));
		return QSize(side, side);
	}

	// 模块数必须按基图口径取（见 PrintItem::_baseModules），用 base.width() 会把
	// 边长按"半个模块"吸附，尺寸跳变粗一倍、和打印点数也对不上
	const int modules = _baseModules(base, _zint.encodedWidth());

	const int dpi = _printerDpi();
	const double pxPerMM = _designPxPerMM();

	// 吸附到"每模块整数个打印点"，屏幕与打印的模块尺寸才一致。
	// 只在用户拖动/改内容时生效；加载模板/撤销重做由 _keepStoredGeometry 拦住，
	// 不会把模板里的边长改掉几像素。
	// 用 floor 不用 round：round 会把边长向上拱（54 → 56），下次保存的就不是设计值
	const int savedSide = qMax(1, qMin(qRound(rect.width()), qRound(rect.height())));
	const double sideMM = savedSide / pxPerMM;
	const int dotsPerModule = qMax(1, static_cast<int>(std::floor(sideMM * dpi / 25.4 / modules)));

	// QR 是正方形，宽高等比吸附
	const int sidePx = qMax(1, qRound(dotsPerModule * modules * pxPerMM * 25.4 / dpi));
	return QSize(sidePx, sidePx);
}

QPixmap PrintQRItem::printPixmap(double rectW, double rectH, double xRate, double yRate)
{
	Q_UNUSED(rectH);
	Q_UNUSED(yRate);
	const QPixmap& base = _basePixmap;
	if (base.isNull())
		return PrintImageItem::printPixmap(rectW, rectH, xRate, yRate);

	const int modules = _baseModules(base, _zint.encodedWidth());

	// 基图 2px/模块 → 先归一成"1 模块 = 1 像素"，再放大到整数打印点，
	// 模块才能严格等宽（直接在 2px/模块的基图上放大得不到奇数点数）
	const QPixmap normalized =
	    (base.width() == modules) ? base : base.scaled(modules, modules, Qt::IgnoreAspectRatio, Qt::FastTransformation);

	// 每个模块 = 整数个打印点，宽高同倍，保持正方形
	const int n = qMax(1, (int)qRound(rectW * xRate / modules));

	// 批量打印时同一元素的模块数与目标边长在整批内不变，位图只需缩放一次
	if (!_printCache.isNull() && _printCacheKey == base.cacheKey() && _printCacheSide == modules * n)
	{
		return _printCache;
	}

	if (n < 2)
	{
		qWarning("二维码打印模块边长仅 %d 个打印点，部分扫码枪可能读不出，"
		         "建议加大尺寸或降低纠错级别",
		         n);
	}

	_printCache = normalized.scaled(modules * n, modules * n, Qt::IgnoreAspectRatio, Qt::FastTransformation);
	_printCacheKey = base.cacheKey();
	_printCacheSide = modules * n;
	return _printCache;
}

void PrintQRItem::updateContent()
{
	// 最小尺寸由基类 setRect() 统一兜（clampToMinSize），这里不再直接改 boundingRect
	// ——直接改既不会 prepareGeometryChange()，也和 _rect 不同步
	PrintImageItem::updateContent();
}

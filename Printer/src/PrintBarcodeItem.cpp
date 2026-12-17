#include "PrintBarcodeItem.h"
#include <QHash>
#include <QDebug>
#include <cmath>

PrintBarcodeItem::PrintBarcodeItem(ItemCate cate, QGraphicsItem* parent) : PrintImageItem(cate, parent) {}

QPixmap PrintBarcodeItem::_generateCode(float height)
{
	static const QHash<int, std::pair<int, bool>> _symbologyMap = {
	    {static_cast<int>(ItemCate::Code128), {BARCODE_CODE128, true}},
	    {static_cast<int>(ItemCate::Code39), {BARCODE_CODE39, true}},
	    {static_cast<int>(ItemCate::EAN13), {BARCODE_EANX, false}},
	    {static_cast<int>(ItemCate::Code93), {BARCODE_CODE93, true}},
	    {static_cast<int>(ItemCate::CodaBar), {BARCODE_CODABAR, true}},
	    {static_cast<int>(ItemCate::UPCA), {BARCODE_UPCA, false}},
	    {static_cast<int>(ItemCate::UPCE), {BARCODE_UPCE, false}},
	};

	int codeType = 0;
	auto it = _symbologyMap.find(static_cast<int>(_printItemDataPtr->itemCate));
	if (it != _symbologyMap.end())
	{
		codeType = it->first;
		_bPaintTxt = it->second;
	}

	_zint.setSymbol(codeType);
	_zint.setText(_printItemDataPtr->content);
	_zint.setShowText(!_bPaintTxt);
	int pixHeight = height;
	if (_bPaintTxt && _printItemDataPtr->txtDisplay.txtPos != TextPos::NUL)
	{
		_textHeight = getTxtSize(_printItemDataPtr->txtDisplay.font).height();
		pixHeight -= _textHeight;
	}

	if (pixHeight < 10)
	{
		pixHeight = 10;
	}

	// 基图：每模块 2 像素（实测，见 snapDisplaySize），条空比例精确。
	// 原来用 render() 缩放到元素矩形，比例 = 元素宽/模块数，几乎永远不是整数，
	// 模块宽度在 1~2 像素间交替，条空比失真——这正是部分扫码枪读不出条码的主因。
	// 显示尺寸由 snapDisplaySize() 吸附到"每模块整数个打印点"；打印尺寸由
	// printPixmap() 按整数打印点/模块放大，条空比例精确（streach 参数不再参与缩放）。
	QPixmap base = _zint.getBarCodePixmap((float)pixHeight);
	if (base.isNull())
	{
		// 内容含码制不支持的字符（Code128 不认汉字/全角符号等）时会走到这里
		qWarning("条码编码失败：%s（内容=\"%s\"）", qPrintable(_zint.lastError()),
		         qPrintable(_printItemDataPtr->content));
	}
	return base;
}

QSize PrintBarcodeItem::snapDisplaySize(const QPixmap& base, const QRectF& rect)
{
	// 只有用户拖拽改尺寸才吸附：宽度是版面设计值，内容变化（MES 每条记录都会改条码内容）
	// 不能改它。打印时 printPixmap() 取最近的整数打印点/模块，误差不超过半个模块。
	if (!_snapGeometryOnUpdate)
	{
		return QSize(qMax(1, qRound(rect.width())), base.height());
	}

	// 模块数必须按基图口径取（EAN/UPC 的基图含静区），否则静区被挤进条空、
	// 条码两侧没有白边，扫码枪容易读不出
	const int modules = _baseModules(base, _zint.encodedWidth());

	const int dpi = _printerDpi();
	const double pxPerMM = _designPxPerMM();

	// 吸附到"每模块整数个打印点"：打印时条空严格等宽。
	// 加载模板/撤销重做由 _keepStoredGeometry 在 updateContent() 里拦住，不会改写模板里的宽度。
	// 下限 1 个打印点（300dpi 下 0.085mm），过窄时 printPixmap() 会告警
	const int savedWidth = qMax(1, qRound(rect.width()));
	const int dotsPerModule = qMax(1, static_cast<int>(std::floor(savedWidth / pxPerMM * dpi / 25.4 / modules)));

	const int widthPx = qMax(1, qRound(dotsPerModule * modules * pxPerMM * 25.4 / dpi));

	// 高度保持（base.height() 已扣掉文字区，updateContent 会再加回来）
	return QSize(widthPx, base.height());
}

QPixmap PrintBarcodeItem::printPixmap(double rectW, double rectH, double xRate, double yRate)
{
	const QPixmap& base = _basePixmap;
	if (base.isNull())
	{
		// 基图为空却还来打印：会退化成把显示位图按原尺寸贴上去，尺寸必然不对
		qWarning("条码打印缺少基图（内容=\"%s\"），已回退到显示位图，打印尺寸不可靠",
		         qPrintable(_printItemDataPtr->content));
		return PrintImageItem::printPixmap(rectW, rectH, xRate, yRate);
	}

	// 基图是每模块 2 像素，先归一到"1 模块 = 1 像素"，
	// 再按整数打印点/模块放大，条空才能严格等宽（2px/模块直接放大无法得到奇数点/模块）。
	// 模块数按基图口径（含 EAN/UPC 的静区），归一化只是无损的 2:1 缩小
	const int modules = _baseModules(base, _zint.encodedWidth());

	const QPixmap normalized = (base.width() == modules)
	                               ? base
	                               : base.scaled(modules, base.height(), Qt::IgnoreAspectRatio, Qt::FastTransformation);

	const int dotsPerModule = qMax(1, (int)qRound(rectW * xRate / modules));
	const int heightDots = qMax(1, (int)qRound(rectH * yRate));

	// 批量打印时同一元素的模块数与目标尺寸在整批内不变，位图只需缩放一次
	if (!_printCache.isNull() && _printCacheKey == base.cacheKey() && _printCacheDpm == dotsPerModule &&
	    _printCacheHeight == heightDots)
	{
		return _printCache;
	}

	// 打印尺寸诊断：设计宽 → 基图 → 模块数 → 每模块打印点。条码打印尺寸异常时看这一行
	qInfo("条码打印：内容=\"%s\" 基图=%dx%d 模块=%d 元素=%.1fx%.1f设计px "
	      "xRate=%.4f 每模块=%d点 输出=%dx%d点(宽%.2fmm)",
	      qPrintable(_printItemDataPtr->content), base.width(), base.height(), modules, rectW, rectH, xRate,
	      dotsPerModule, modules * dotsPerModule, heightDots,
	      xRate > 0.0 ? (modules * dotsPerModule) / (xRate * _designPxPerMM()) : 0.0);

	if (dotsPerModule < 2)
	{
		qWarning("条码打印模块宽度仅 %d 个打印点，激光扫码枪可能读不出，建议加宽条码", dotsPerModule);
	}

	_printCache = normalized.scaled(modules * dotsPerModule, heightDots, Qt::IgnoreAspectRatio, Qt::FastTransformation);
	_printCacheKey = base.cacheKey();
	_printCacheDpm = dotsPerModule;
	_printCacheHeight = heightDots;
	return _printCache;
}

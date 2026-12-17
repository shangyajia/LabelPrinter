#include "PrintItem.h"
#include "PrintRelation.h"
#include <QGraphicsScene>
#include <QCursor>
#include <QGraphicsSceneHoverEvent>
#include <QPainter>
#include <QPrinter>
#include <QPrinterInfo>
#include <QDebug>
#include <QJsonDocument>
#include <windows.h>
#include <cmath>
#include <QPolygon>
#include <array>
#include <functional>

PrintItem::PrintItem(ItemCate _itemCate, QGraphicsItem* parent)
    : QAbstractGraphicsShapeItem(parent), _printItemDataPtr(new PrintItemData()),
      _selectedPen(QPen(Qt::red, 1, Qt::PenStyle::DashLine)), _cursorBrush(QBrush(QColor(0, 0, 255))),
      _itemStatus(ItemStatus::Drawing), _stretchDir(-1)
{
	_printItemDataPtr->itemCate = _itemCate;
	setFlags(QGraphicsItem::ItemIsSelectable | QGraphicsItem::ItemIsMovable | QGraphicsItem::ItemIsFocusable);
	this->setAcceptHoverEvents(true);

	// 构造时还没进场景；真正入场景时由 itemChange(ItemSceneHasChanged) 登记
}

double PrintItem::_designPxPerMM()
{
	static const double cached = []() -> double {
		HDC dc = GetDC(nullptr);
		int dpi = 96;

		if (nullptr != dc)
		{
			dpi = GetDeviceCaps(dc, LOGPIXELSX);
			ReleaseDC(nullptr, dc);
		}

		if (dpi <= 0)
			dpi = 96;

		return dpi / 25.4;
	}();

	return cached;
}

int PrintItem::_printerDpi()
{
	// 目标机型 POSTEK G-3106 固定 300dpi，模板里存的宽度都是按 300dpi 吸附出来的
	// 整数打印点/模块；跨机器时默认打印机可能不是 300，必须硬编码 300 才能一致
	return 300;
}

int PrintItem::_baseModules(const QPixmap& base, int encodedWidth)
{
	if (base.isNull())
		return qMax(1, encodedWidth);

	// 基图固定 2 像素/模块；宽度是奇数说明口径变了，退回 encodedWidth 兜底
	if (0 == base.width() % 2)
		return qMax(1, base.width() / 2);

	return qMax(1, encodedWidth);
}

double PrintItem::_dotsToDesignPx(double dots)
{
	const int dpi = _printerDpi();
	if (dpi <= 0)
		return dots;

	// dot → 毫米 → 设计像素
	return dots * _designPxPerMM() * 25.4 / dpi;
}

PrintItem::~PrintItem()
{
	_items.removeOne(this);

	if (_printItemDataPtr)
		delete _printItemDataPtr;
}

QVariant PrintItem::itemChange(GraphicsItemChange change, const QVariant& value)
{
	if (change == ItemSceneHasChanged)
	{
		// value 是新场景（离开场景时为 nullptr）。
		// 只在场景里登记：撤销栈里的元素对象还活着但不在场景中，不能被打印。
		QGraphicsScene* newScene = value.value<QGraphicsScene*>();
		if (nullptr == newScene)
		{
			_items.removeOne(this);
		}
		else if (!_items.contains(this))
		{
			_items.push_back(this); // 追加到末尾 = 保持“先建先画”的顺序
		}
	}

	return QAbstractGraphicsShapeItem::itemChange(change, value);
}

void PrintItem::mousePressEvent(QGraphicsSceneMouseEvent* event)
{
	QGraphicsItem::mousePressEvent(event);

	if (_itemStatus == ItemStatus::NUL)
	{
		if (_stretchDir == -1)
		{
			_itemStatus = ItemStatus::Moving;
			this->setCursor(Qt::SizeAllCursor);
		}
		else
		{
			_itemStatus = ItemStatus::Resizing;
		}
	}
	// 保存当前的一些信息
	m_pressedPos = event->scenePos();

	// 判断 Ctrl 是否按下
	if (event->modifiers() & Qt::ControlModifier)
	{
		this->setSelected(!this->isSelected());
	}
	else
	{
		emit printItemClickSignal(this);
	}
}

void PrintItem::mouseMoveEvent(QGraphicsSceneMouseEvent* event)
{
	// prepareGeometryChange();

	if (_itemStatus != ItemStatus::Drawing)
	{
		// 获取场景坐标和本地坐标
		QPointF scenePos = event->scenePos();
		// 计算偏移
		qreal xInterval = scenePos.x() - m_pressedPos.x();
		qreal yInterval = scenePos.y() - m_pressedPos.y();

		if (_itemStatus == ItemStatus::Moving)
		{
			// 平移落到 rect 上，由 Printer 统一处理（还要带上同选的其它元素）
			if (!qFuzzyIsNull(xInterval) || !qFuzzyIsNull(yInterval))
				emit printItemDragSignal(this, xInterval, yInterval);

			m_pressedPos = scenePos;
			moving();
			_isModify = true;
		}
		else if (_itemStatus == ItemStatus::Resizing)
		{
			QRectF rect = _printItemDataPtr->boundingRect;
			static const std::array<std::function<void(QRectF&, qreal, qreal)>, 8> _stretchHandlers = {
			    [](QRectF& r, qreal x, qreal y) { r.setTopLeft(r.topLeft() + QPointF(x, y)); },
			    [](QRectF& r, qreal x, qreal y) { r.setTop(r.top() + y); },
			    [](QRectF& r, qreal x, qreal y) { r.setTopRight(r.topRight() + QPointF(x, y)); },
			    [](QRectF& r, qreal x, qreal y) { r.setRight(r.right() + x); },
			    [](QRectF& r, qreal x, qreal y) { r.setBottomRight(r.bottomRight() + QPointF(x, y)); },
			    [](QRectF& r, qreal x, qreal y) { r.setBottom(r.bottom() + y); },
			    [](QRectF& r, qreal x, qreal y) { r.setBottomLeft(r.bottomLeft() + QPointF(x, y)); },
			    [](QRectF& r, qreal x, qreal y) { r.setLeft(r.left() + x); },
			};
			if (_stretchDir >= 0 && _stretchDir < (int)_stretchHandlers.size())
				_stretchHandlers[_stretchDir](rect, xInterval, yInterval);

			m_pressedPos = scenePos;
			setRect(rect);
			// resizing();
			_isModify = true;
		}
	}

	if (nullptr != scene())
	{
		scene()->update();
	}

	emit printItemMoveSignal(this);
}

void PrintItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event)
{
	// 9-18修改
	if (_itemStatus == ItemStatus::Resizing)
	{
		resizing();
	}
	else if (_itemStatus == ItemStatus::Moving)
	{
		// 一次拖动只留一条撤销命令
		emit printItemDragFinishedSignal(this);
	}
	_itemStatus = ItemStatus::NUL;
	_stretchDir = -1;
	this->setCursor(Qt::ArrowCursor);
}

void PrintItem::resizing() {}

void PrintItem::moving() {}

void PrintItem::updateContent()
{
	QPointF centerPos = boundingRect().center();
	setTransformOriginPoint(centerPos);
	setRotation(_printItemDataPtr->rotationAngle);
}

void PrintItem::hoverMoveEvent(QGraphicsSceneHoverEvent* event)
{
	if (this->isSelected())
	{
		QPointF pt = event->pos();

		_stretchDir = _mousePosInCursorRects(pt);
		static const std::array<Qt::CursorShape, 8> _stretchCursors = {
		    Qt::SizeFDiagCursor, // 0
		    Qt::SizeVerCursor,   // 1
		    Qt::SizeBDiagCursor, // 2
		    Qt::SizeHorCursor,   // 3
		    Qt::SizeFDiagCursor, // 4
		    Qt::SizeVerCursor,   // 5
		    Qt::SizeBDiagCursor, // 6
		    Qt::SizeHorCursor,   // 7
		};
		if (_stretchDir >= 0 && _stretchDir < (int)_stretchCursors.size())
			this->setCursor(_stretchCursors[_stretchDir]);
		else
			this->setCursor(Qt::ArrowCursor);
	}
}

void PrintItem::hoverLeaveEvent(QGraphicsSceneHoverEvent* event)
{
	_stretchDir = -1;
	this->setCursor(Qt::ArrowCursor);
}

void PrintItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event)
{
	emit printItemDbClickSignal(this);

	return QGraphicsItem::mouseDoubleClickEvent(event);
}

void PrintItem::setId(int id)
{
	_printItemDataPtr->id = id;
}

const int PrintItem::getId() const
{
	return _printItemDataPtr->id;
}

// void PrintItem::setRelationalId(int id)
//{
//	_printItemDataPtr->relationalId = id;
//
//	for (const auto item : _items)
//	{
//		if (item->getPrintItemData()->id == id)
//		{
//			setContent(item->getPrintItemData()->content);
//		}
//	}
// }
//
// const int PrintItem::getRelationalId() const
//{
//	return _printItemDataPtr->relationalId;
// }

void PrintItem::setContent(const QString& content)
{
	if (_printItemDataPtr->content == content)
		return;
	_printItemDataPtr->content = content;

	SubStr sub;
	sub.content = content;
	sub.relationalId = 0;
	sub.contentType = ContentType_Barcode | ContentType_Display;

	_printItemDataPtr->subStr.push_back(sub);

	_printItemDataPtr->txtDisplay.content = content;

	updateContent();

	_isModify = true;
}

const QString PrintItem::getContent() const
{
	return _printItemDataPtr->content;
}

bool PrintItem::updateDataFrmSource(const QJsonObject& json, QString& err)
{
	const QString oldBarcode = _printItemDataPtr->content;
	const QString oldDisplay = _printItemDataPtr->txtDisplay.content;

	_printItemDataPtr->updateSubStrDataFrmSource(json, err);
	updateBarcodeAndDisplayContent();

	return _printItemDataPtr->content != oldBarcode || _printItemDataPtr->txtDisplay.content != oldDisplay;
}

void PrintItem::updateBarcodeAndDisplayContent()
{
	// 纯聚合：只由 subStr 推出 content / txtDisplay.content，不碰 _isModify。
	//
	// 本函数在打印、关联传播、模板加载时都会被调用，这些都不是"用户修改"；
	// 原来在循环里置 _isModify = true，会把模板标脏，关窗口时误提示保存。
	// 真正的编辑动作（setContent / setPrintItemData / 增删项目）各自负责置脏。
	QString barcode;
	QString display;
	barcode.reserve(64);
	display.reserve(64);

	for (const auto& sub : _printItemDataPtr->subStr)
	{
		if (sub.contentType & ContentType_Barcode)
			barcode += sub.content;

		if (sub.contentType & ContentType_Display)
			display += sub.content;
	}

	_printItemDataPtr->content = barcode;
	_printItemDataPtr->txtDisplay.content = display;
}

void PrintItem::setFont(const QFont& font)
{
	_printItemDataPtr->txtDisplay.font = font;
	updateContent();
	_isModify = true;
}

const QFont PrintItem::getFont() const
{
	return _printItemDataPtr->txtDisplay.font;
}

void PrintItem::setItemCate(ItemCate cate)
{
	_printItemDataPtr->itemCate = cate;
	updateContent();
	_isModify = true;
}

const ItemCate PrintItem::itemCate() const
{
	return _printItemDataPtr->itemCate;
}

void PrintItem::setTextAlignment(Qt::Alignment alignment)
{
	_printItemDataPtr->txtDisplay.alignment = alignment;
	updateContent();
	_isModify = true;
}

const Qt::Alignment PrintItem::getTextAlignment() const
{
	return _printItemDataPtr->txtDisplay.alignment;
}

void PrintItem::setPrintItemData(PrintItemData* printItemData)
{
	QJsonObject oldObj;
	oldObj << *_printItemDataPtr;

	QJsonObject newObj;
	newObj << *printItemData;

	QJsonDocument oldJsonDoc(oldObj);
	QByteArray oldByteArr = oldJsonDoc.toJson(QJsonDocument::Compact);

	QJsonDocument newJsonDoc(newObj);
	QByteArray newByteArr = newJsonDoc.toJson(QJsonDocument::Compact);

	_isModify = oldByteArr != newByteArr;

	*_printItemDataPtr = *printItemData;

	// 模板文件（含旧版本）里可能存着 0 宽/0 高的元素，加载时同样抬到最小尺寸
	if (!minSize().isEmpty())
	{
		_printItemDataPtr->boundingRect = clampToMinSize(_printItemDataPtr->boundingRect, minSize());
	}

	setRotation(_printItemDataPtr->rotationAngle);

	_cursorRects.clear();

	// 本次改动可能影响下游关联项：重建关系图后只从自己这一项往下推
	DepGraph deps;
	deps.build();
	deps.seed(_printItemDataPtr->id);

	// 加载模板 / 撤销重做都走这里：几何以传入的数据为准，
	// 不允许 updateContent() 再按字体、位图把宽高程算一遍
	_keepStoredGeometry = true;
	deps.propagate();
	_keepStoredGeometry = false;

	_itemStatus = ItemStatus::NUL;
	// updateContent();
}

PrintItemData* PrintItem::getPrintItemData()
{
	_printItemDataPtr->rotationAngle = this->rotation();
	return _printItemDataPtr;
}

void PrintItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget)
{
	painter->save();
	_paintContent(painter);
	if (this->isSelected())
	{
		painter->save();
		painter->setPen(_selectedPen);
		painter->drawRect(_printItemDataPtr->boundingRect);
		_drawCursorRects(painter);
		painter->restore();
	}
	painter->restore();
}

void PrintItem::rotatePainter(QPainter* painter)
{
	QPointF center = boundingRect().center(); // 获取矩形的中心点
	painter->translate(center.x(), center.y());
	painter->rotate(this->rotation());
	painter->translate(-center.x(), -center.y()); // 原点移回原位
}

void PrintItem::_drawCursorRects(QPainter* painter)
{
	painter->setPen(Qt::NoPen);
	painter->setBrush(_cursorBrush);

	if (_cursorRects.isEmpty())
	{
		QPoint offset(_cursorSize.width() / 2, _cursorSize.height() / 2);
		_cursorRects.push_back(QRectF(_printItemDataPtr->boundingRect.topLeft() - offset, _cursorSize));
		_cursorRects.push_back(
		    QRectF(QPoint(_printItemDataPtr->boundingRect.left() + _printItemDataPtr->boundingRect.width() / 2,
		                  _printItemDataPtr->boundingRect.top()) -
		               offset,
		           _cursorSize));
		_cursorRects.push_back(QRectF(_printItemDataPtr->boundingRect.topRight() - offset, _cursorSize));
		_cursorRects.push_back(
		    QRectF(QPoint(_printItemDataPtr->boundingRect.right(),
		                  _printItemDataPtr->boundingRect.top() + _printItemDataPtr->boundingRect.height() / 2) -
		               offset,
		           _cursorSize));
		_cursorRects.push_back(QRectF(_printItemDataPtr->boundingRect.bottomRight() - offset, _cursorSize));
		_cursorRects.push_back(
		    QRectF(QPoint(_printItemDataPtr->boundingRect.left() + _printItemDataPtr->boundingRect.width() / 2,
		                  _printItemDataPtr->boundingRect.bottom()) -
		               offset,
		           _cursorSize));
		_cursorRects.push_back(QRectF(_printItemDataPtr->boundingRect.bottomLeft() - offset, _cursorSize));
		_cursorRects.push_back(
		    QRectF(QPoint(_printItemDataPtr->boundingRect.left(),
		                  _printItemDataPtr->boundingRect.top() + _printItemDataPtr->boundingRect.height() / 2) -
		               offset,
		           _cursorSize));
	}

	painter->drawRects(_cursorRects);
}

int PrintItem::_mousePosInCursorRects(const QPointF& pt)
{
	for (size_t i = 0, len = _cursorRects.size(); i < len; ++i)
	{
		if (_cursorRects.at(i).contains(pt))
		{
			return i;
		}
	}
	return -1;
}

QRectF PrintItem::rect() const
{
	return _printItemDataPtr->boundingRect;
}

QRectF PrintItem::clampToMinSize(const QRectF& rect, const QSizeF& minSize)
{
	QRectF ret = rect;

	if (ret.width() < minSize.width())
	{
		ret.setWidth(minSize.width()); // 左边界不动
	}

	if (ret.height() < minSize.height())
	{
		ret.setHeight(minSize.height()); // 上边界不动
	}

	return ret;
}

void PrintItem::setRect(const QRectF& rect)
{
	// 拖拽改大小、属性栏输入、画图过程、撤销重做都走这里，统一兜最小尺寸
	const QRectF fixedRect = clampToMinSize(rect, minSize());

	prepareGeometryChange();
	_cursorRects.clear();
	_printItemDataPtr->boundingRect = fixedRect;
	_rect = _printItemDataPtr->boundingRect.adjusted(-_cursorSize.width() / 2, -_cursorSize.height() / 2,
	                                                 _cursorSize.width() / 2, _cursorSize.height() / 2);
}

inline void PrintItem::setRect(qreal x, qreal y, qreal w, qreal h)
{
	setRect(QRectF(x, y, w, h));
}

void PrintItem::setItemStatus(ItemStatus status)
{
	_itemStatus = status;
}

QSize PrintItem::getTxtSize(const QFont& font) const
{
	QFontMetrics fm(font);
	return QSize(fm.width(_printItemDataPtr->content), fm.height());
}

QPixmap PrintItem::getPixmap(int width, int height)
{
	// 纸张尺寸异常时（模板解析失败等）会传进 0 或负值，QPixmap 会告警且后续绘画无意义
	if (width <= 0 || height <= 0)
		return QPixmap();

	QPixmap pixmap(width, height);
	// pixmap.fill(Qt::transparent);
	pixmap.fill(Qt::white);

	QPainter painter(&pixmap);

	// 元素几何就是设计像素（1 设计像素 = 1 目标像素），无需缩放直接绘制
	for (const auto& item : _items)
	{
		item->getPixmap(painter);
	}

	painter.end();
	return pixmap;
}

QFont PrintItem::toPrintFont(const QFont& font, double yRate)
{
	QFont ft(font);

	// pointSizeF() 可能未被设置（用 setPixelSize 设的字体会返回 -1），这里兜住
	double pixel = font.pixelSize();
	if (font.pointSizeF() > 0.0)
	{
		// pt → 设计像素必须与 mm2Pix 的 dpi 同源，否则文字的物理字号漂移。
		// 复用 _designPxPerMM() 的静态缓存：原先每次绘制都 GetDC/GetDeviceCaps，
		// 批量打印时每张、每个文字元素各两次系统调用
		pixel = font.pointSizeF() / 72.0 * _designPxPerMM() * 25.4;
	}

	const double printerPixel = pixel * yRate;

	if (printerPixel >= 1.0)
	{
		ft.setPixelSize(qRound(printerPixel));
	}

	return ft;
}

void PrintItem::drawPrintText(QPainter& painter, const QFont& font, const QRectF& rect, Qt::Alignment alignment,
                              const QString& text)
{
	if (text.isEmpty())
		return;

	painter.setFont(font);
	QFontMetricsF fm(font);

	// ink bounding rect：相对原点 (0,0) 的实际墨色边界
	// left < 0 表示首字符的 leftBearing 向左超出基线原点
	// bottom < 0 表示 descender 向下超出基线
	const QRectF ink = fm.boundingRect(QRectF(0, 0, 0, 0), 0, text);
	const double advance = fm.horizontalAdvance(text);

	// 基线 y：先取 ascent 作为顶部基准，再按垂直对齐调整
	double baselineY;
	const double ascent = fm.ascent();
	const double descent = fm.descent();
	const double textH = ascent + descent;

	if (alignment & Qt::AlignTop)
	{
		baselineY = rect.top() + ascent;
	}
	else if (alignment & Qt::AlignBottom)
	{
		baselineY = rect.bottom() - descent;
	}
	else
	{
		// 默认垂直居中
		baselineY = rect.center().y() + ascent / 2.0 - descent / 2.0;
	}

	// 基线 x：先处理水平对齐，再减去 ink.left() 把首字的 leftBearing 拉回来
	double originX;

	// 先只留水平位
	const Qt::Alignment hAlign = alignment & (Qt::AlignLeft | Qt::AlignRight | Qt::AlignHCenter);
	if (hAlign & Qt::AlignRight)
	{
		originX = rect.right() - advance;
	}
	else if (hAlign & Qt::AlignHCenter)
	{
		originX = rect.center().x() - advance / 2.0;
	}
	else
	{
		originX = rect.left();
	}

	// 关键一步：基线原点往左挪 ink.left()，让首字墨色的最左边界刚好贴到 rect 边界
	// 否则 originX = rect.left() 时，首字 leftBearing 为负的部分会被 rect 裁掉
	// （drawText(point, text) 不会裁剪，只要我们给对了起点）
	originX -= ink.left();

	painter.drawText(QPointF(originX, baselineY), text);
}

void PrintItem::drawItem2Painter(QPainter& painter, double xRate, double yRate)
{
	for (const auto& item : _items)
	{
		painter.save();
		item->_drawItem2Painter(painter, xRate, yRate);
		painter.restore();
	}
}

const QList<PrintItem*> PrintItem::getPrintItems()
{
	// 双保险：_items 只在入场景时登记，这里再按 scene() 过滤一次，
	// 保证"删掉的元素不会被打印"
	QList<PrintItem*> ret;
	ret.reserve(_items.size());

	for (auto* item : _items)
	{
		if (nullptr != item && nullptr != item->scene())
		{
			ret.push_back(item);
		}
	}

	return ret;
}

QList<PrintItem*> PrintItem::printItemsInScene(QGraphicsScene* scene)
{
	QList<PrintItem*> ret;
	if (nullptr == scene)
		return ret;

	// AscendingOrder = 自下而上，即元素加入场景的先后顺序（与绘制顺序一致）
	for (auto* item : scene->items(Qt::AscendingOrder))
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem)
			continue; // 选择框等非打印元素

		ret.push_back(printItem);
	}

	return ret;
}

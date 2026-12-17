#pragma once
#include <QAbstractGraphicsShapeItem>
#include <QPen>
#include <QBrush>
#include <QVector>
#include <QSizeF>
#include "Header.hpp"

class DepGraph;

enum class ItemStatus : int
{
	NUL,
	Drawing,
	Moving,
	Resizing
};

/**
 * @brief 打印元素基类 — Template Method 模式
 *
 * 子类只需实现 _paintContent() 绘制内容，基类负责：
 *   save/restore → _paintContent() → 选择框/光标 → 公共逻辑
 *
 * 交互流程：Drawing → Moving/Resizing → NUL
 */
class PrintItem : public QObject, public QAbstractGraphicsShapeItem
{
	Q_OBJECT
public:
	PrintItem(ItemCate _itemCate, QGraphicsItem* parent = nullptr);
	virtual ~PrintItem();

signals:
	void printItemDbClickSignal(PrintItem* item);
	void printItemClickSignal(PrintItem* item);
	/// @brief 元素位置/尺寸发生变化（拖拽过程中每帧都会发）
	void printItemMoveSignal(PrintItem* item);

	/// @brief 拖拽中：请把选中项整体平移 (dx, dy)（场景坐标增量）。
	///        mouseMoveEvent 不调基类，Qt 的 ItemIsMovable 自动移动在这里是失效的，
	///        元素的几何又存在 rect() 里（pos 恒为 0，打印也只认 rect），
	///        所以拖动必须由接收方改 rect 落到位。
	void printItemDragSignal(PrintItem* item, qreal dx, qreal dy);

	/// @brief 拖拽结束：把整段拖动合并成一条撤销命令（否则每帧一条，撤销栈会被淹没）
	void printItemDragFinishedSignal(PrintItem* item);

public:
	void setId(int id);
	const int getId() const;

	/*void setRelationalId(int id);
	const int getRelationalId() const;*/
	void setModfiy(bool bModify) { _isModify = bModify; }
	bool isModfiy() const { return _isModify; }

	void setContent(const QString& content);
	const QString getContent() const;

	void updateBarcodeAndDisplayContent();

	/// @brief 从数据源刷新各子串内容。
	/// @param err 出错时写入说明（字段映射不到等）
	/// @return 内容是否发生变化。关联项的传播交给 DepGraph，不在本函数里做。
	bool updateDataFrmSource(const QJsonObject& json, QString& err);

	void setFont(const QFont& font);
	const QFont getFont() const;

	void setItemCate(ItemCate cate);
	const ItemCate itemCate() const;

	void setTextAlignment(Qt::Alignment alignment);
	const Qt::Alignment getTextAlignment() const;

	QRectF rect() const;
	virtual void setRect(const QRectF& rect);
	inline void setRect(qreal x, qreal y, qreal w, qreal h);

	/// @brief 所有元素的最小宽度/高度（设计像素，约 3mm@96dpi，与二维码下限一致）。
	/// 元素被拖成 0 宽/0 高后既画不出来，打印时还会除零，这里统一兜底。
	static constexpr qreal kMinWidth = 12.0;
	static constexpr qreal kMinHeight = 12.0;

	/// @brief 本类型的最小尺寸；线条允许退化（0 高=水平线，0 宽=垂直线）
	virtual QSizeF minSize() const { return QSizeF(kMinWidth, kMinHeight); }

	/// @brief 把宽/高抬到 minSize 之上，左/上边界不动
	static QRectF clampToMinSize(const QRectF& rect, const QSizeF& minSize);

	void setItemStatus(ItemStatus status);

	QSize getTxtSize(const QFont& font) const;

	void setPrintItemData(PrintItemData* printItemData);
	PrintItemData* getPrintItemData();

	static QPixmap getPixmap(int width, int height);

	/// @brief 打印用字体：把 pt 按屏幕 dpi（与 _fXRatio/_fYRatio 同源的 GetDeviceCaps）
	///        折成设计像素，再乘 yRate 换成打印点。
	///        原来这段换算在图片元素和文本元素里各写了一遍，容易改一处漏一处。
	/// @param yRate 打印点 / 设计像素
	static QFont toPrintFont(const QFont& font, double yRate);

	/// @brief 在指定 rect 里按 alignment 绘制文字，**不会裁掉首尾字**。
	///        QPainter::drawText(rect, ...) 会把基线原点放在 rect.left()，
	///        但首 glyph 的 leftBearing / 尾 glyph 的 rightBearing 可能超出
	///        设计 rect（TrueType hinting 不同设备上差异明显），在 300dpi 下
	///        就是 0.2mm 级别——首尾字被裁一小截。
	///        这里先度量打印字体的 ink bounds，把基线起点左移 ink.left()，
	///        再用 drawText(point, text) 绘制，避开 rect 裁剪。
	static void drawPrintText(QPainter& painter, const QFont& font, const QRectF& rect, Qt::Alignment alignment,
	                          const QString& text);

	/// @brief 当前**在场景里**的所有打印元素，按加入场景的先后排序（= 绘制顺序）。
	///        从场景移除但对象还活着的元素（撤销栈里的）不会出现在结果里。
	static const QList<PrintItem*> getPrintItems();

	/// @brief 直接取某个场景里的打印元素（打开模板时场景可能不止一个）。
	static QList<PrintItem*> printItemsInScene(QGraphicsScene* scene);

	static void drawItem2Painter(QPainter& painter, double xRate, double yRate);

protected:
	void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget = nullptr) override;

	/// @brief 设计像素/毫米（与 PrinterPrivate::_fXRatio 同源：屏幕 LOGPIXELSX）
	static double _designPxPerMM();

	/// @brief 打印机分辨率（与 PrinterDevice 同源：默认打印机，取不到时按 300dpi 兜底）
	static int _printerDpi();

	/// @brief 基图对应的模块总数。zint 基图固定 2 像素/模块，但 EAN/UPC 的基图还含
	///        静区（EAN13：95 条空 + 18 静区 = 113 模块 → 226px），与 encodedWidth()
	///        只数条空模块不同，布局与打印必须用基图口径，否则静区会被压缩掉
	static int _baseModules(const QPixmap& base, int encodedWidth);

	/// @brief 打印点 → 设计像素。线宽/圆角等以 dot 存储的属性在屏幕上绘制前要换算，
	///        否则屏幕看到的粗细是纸面的 300/96 ≈ 3.125 倍
	static double _dotsToDesignPx(double dots);

	/// @brief 维护 _items：只在元素真正位于场景中时登记。
	///        撤销/重做会把元素移出/移回场景而对象不析构，靠这里同步，
	///        否则"已删除"的元素仍会被打印出来。
	QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

	void rotatePainter(QPainter* painter);

	virtual void updateContent();

	/// @brief 为 true 时 updateContent() 不得改几何：加载模板 / 撤销重做时
	///        元素宽高以 PrintItemData 为准，不能被按位图算出来的值覆盖。
	///        目前只有条码/二维码（PrintImageItem）使用；TXT 的宽高由字体重算，不看这个标志
	bool _keepStoredGeometry = false;

	/// @brief 为 true 时才允许 updateContent() 把几何吸附到"整数打印点/模块"。
	///        只有用户拖拽改尺寸（resizing）才置位：改内容、换字体也会走 updateContent，
	///        若在那里吸附，模块数一变就按 floor 把宽度往下削，打印出来会一次比一次窄。
	bool _snapGeometryOnUpdate = false;

	virtual void resizing();

	virtual void moving();

	virtual void _paintContent(QPainter* painter) = 0;

	virtual void getPixmap(QPainter& painter) = 0;

	virtual void _drawItem2Painter(QPainter& painter, double xRate, double yRate) = 0;

protected:
	virtual void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
	virtual void mouseMoveEvent(QGraphicsSceneMouseEvent* event) override;
	virtual void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
	virtual void hoverMoveEvent(QGraphicsSceneHoverEvent* event) override;
	virtual void hoverLeaveEvent(QGraphicsSceneHoverEvent* event) override;
	virtual void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;

private:
	friend class DepGraph; // 关联传播需要调用 protected 的 updateContent()

	void _drawCursorRects(QPainter* painter);
	int _mousePosInCursorRects(const QPointF& pt);

protected:
	PrintItemData* _printItemDataPtr;

protected:
	QRectF _rect;
	QPen _selectedPen;
	QBrush _cursorBrush;
	int _stretchDir;
	bool _isModify = true;

protected:
	ItemStatus _itemStatus;
	QPointF m_pressedPos;

	QVector<QRectF> _cursorRects; // leftTop 逆时针

	const static inline QSizeF _cursorSize = QSizeF(3, 3);

	static inline QList<PrintItem*> _items;
};

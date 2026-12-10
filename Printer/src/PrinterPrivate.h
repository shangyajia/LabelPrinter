#pragma once

#include <vector>
#include <QString>
#include <memory>
#include <QGraphicsScene>
#include <QSet>
#include <QGraphicsRectItem>
#include <functional>

#include "Header.hpp"
#include "PrinterDevice.h"
#include "PrintTextItem.h"

#include "Struct/MESTrx.h"

#include <QUndoStack>

enum class Direction { H, V };



class IRemotePrint;
class QPainter;
class DepGraph;

struct ItemRect
{
	PrintItem* item = nullptr;
	QRectF rect;
};

/**
 * @brief 打印机状态与数据模型 — Model 层
 *
 * 持有场景、打印方向、撤销栈等核心状态。
 * 所有修改操作设置 _isModify = true，触发关闭时的保存提示。
 */
class PrinterPrivate :public QObject
{
	Q_OBJECT

public:
	PrinterPrivate(QObject* parent = nullptr);
	~PrinterPrivate();

	/**
	 * @brief 一次打印作业（一个 StartDoc/EndDoc），内部可输出多页。
	 *
	 * 标签打印机（POSTEK 等）在每个作业结束时都会走纸定位/回退，
	 * 一张标签一个作业会让机械回差逐张累积，最后打到标签缝隙上。
	 * 批量打印应共用一个 PrintJob，用 printPage() 逐张输出（内部走 newPage）。
	 *
	 * 用法：
	 *   PrinterPrivate::PrintJob job(printerPrivate);
	 *   if (!job.isValid()) return "打印机初始化失败";
	 *   for (...) { ...; if (!job.printPage()) return "打印失败"; }
	 * 析构时自动 painter.end()，中途 return 也不会漏掉收尾。
	 */
	class PrintJob
	{
	public:
		explicit PrintJob(PrinterPrivate* pp);
		~PrintJob();

		PrintJob(const PrintJob&) = delete;
		PrintJob& operator=(const PrintJob&) = delete;

		bool isValid() const { return _valid; }

		/// @brief 把当前场景作为一页输出（DEBUG 构建导出 PNG，不驱动打印机）
		bool printPage();

	private:
		bool _begin();

		PrinterPrivate* _pp = nullptr;
		QPainter* _painter = nullptr;
		bool _valid = false;
		bool _firstPage = true;
		int _pageIndex = 0;
	};

signals:
	void addPintItemSignal(const PrintItem* printItem);

public:
	void createRemotePrint(const QString& cate);

	bool openFile(const QString& customer, const QString& pol, const QString& labelType);
	bool saveFile(const QString& customer, const QString& pol, const QString& labelType);
	void reset();

	int mm2Pix(double mm, Direction dir) const;
	double pix2mm(double pix, Direction dir) const;

	/// @brief 当前打印机的分辨率（dpi，如 G-3106 = 300）；取不到时返回 0。
	int printerDpi() const;

	/// @brief 创建并插入一个打印元素。
	/// @param undoable true 立即记入撤销栈（粘贴等）；false 只落到场景里，
	///        等内容确认后由 commitAddItem 补记（交互式画图，取消时不残留命令）
	PrintItem* addPrintItem(ItemCate cate, bool undoable = true);

	/// @brief 把已经画好的元素记入撤销栈
	void commitAddItem(PrintItem* printItem);

	QList<QGraphicsItem*> selectedItems() const;

	void printRemote();

	//打印标签不更新数据
	bool print();

	//补打标签 返回ErrorMsg
	QString printById(int id);

	//批量补打标签 返回ErrorMsg
	QString printByTrxGuid(const QString& trxGuid);

	//打印标签，并更新数据 返回ErrorMsg
	//QString printCreate(const QString& CustomerId, const QString& PackageType, bool isCombinedBox);

	//打印结束标签
	void printEndLabel(const QString& lineID, const QString& pkgType, const QString& woID);

	QVector<QRectF> selectedRects() const;
	QRectF selectedRectByAlignment(Qt::Alignment alignment) const;

	void rectAlign(std::function<void(QRectF& rect)> func);
	void alignLeft();
	void alignHCenter();
	void alignRight();

	void alignTop();
	void alignVCenter();
	void alignBottom();
	void hDistribute();
	void vDistribute();
	void distribute(std::function<void(QVector<ItemRect>&)> fnSort, std::function<void(QRectF& currRect, const QRectF& prevRect)> fnPos);

	void rectPos(std::function<void(QRectF& rect)> func);
	void setLeftPos(double pos);
	void setTopPos(double pos);
	void setWidth(double width);
	void setHeight(double height);

	void rotate(double angle);

	void moveOne2HCenter(PrintItem* item);
	void moveOne2VCenter(PrintItem* item);

	bool isModify() const;

	bool getCustPolByWo(const QString& woId, QString& customId, QString& pol);
	

private:
	
	QString _printByRecord(const QString& strJson);

	/// @brief 用一条记录刷新元素内容并传播依赖；数据为空返回 false（err 已填）
	bool _updateByRecord(const QString& strJson, DepGraph& deps, QString& err);

	/// @brief 按模板尺寸 + 打印方向设置纸张，横向时物理尺寸交换
	bool _applyPrintPageSize();

	/// @brief 把当前场景画到 painter 上（坐标换算集中在这里）
	void _drawCurrentPage(QPainter& painter);	

public:
	PaperSize _paperSize;

	//打印方向
	QPrinter::Orientation _orientation = QPrinter::Portrait;

	QGraphicsScene* _scene;
	QGraphicsView* _fullView; //观察整个Scene

	PrintItem* _currentPrintItem;

	QString _appDir;
	ItemCate _state;
	double _fXRatio = 0.0, _fYRatio = 0.0;	// 构造里才赋值，先给 0 防未初始化

	PrinterDevice _printerDevice;

	QGraphicsRectItem* _selectedRect;

	QVector<PrintItemData> _copyItems;

	Authority _authority;

	bool _isPrinting = false;

	QUndoStack* _undoStack = nullptr;

	bool _isModify = false;

	std::unique_ptr<IRemotePrint> _remotePrintPtr = nullptr;

};

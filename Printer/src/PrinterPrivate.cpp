#include "PrinterPrivate.h"
#include <QCoreApplication>
#include <QSettings>
#include <QFile>
#include <QDir>
#include <QStandardPaths>
#include <windows.h>
#include <QPen>
#include <QDateTime>
#include <QJsonDocument>
#include <QMessageBox>
#include <QPainter>
#include <QDebug>
#include <QGraphicsView>

#include <QPrintPreviewWidget>
#include <QPageSetupDialog>

#include "PrintItemRegistry.h"
#include "PrintRelation.h"

#include "Service/LabelService.h"

#include "WebService.hpp"
#include "Struct/WebservicePOJO.h"

#include "Config/Config.h"
#include "AppData/AppData.h"
#include "Service/MESTrxService.h"
#include "Service/LabelPrintRecordService.h"
#include "Print/RemotePrint/IRemotePrint.h"

#include "undo/AddCommand.h"
#include "undo/RectCommand.h"
#include "undo/RotateCommand.h"
#include "Utils.hpp"

#pragma execution_character_set("utf-8")

PrinterPrivate::PrinterPrivate(QObject* parent)
	: QObject(parent)
	, _state(ItemCate::NUL)
	, _scene(new QGraphicsScene())
	, _currentPrintItem(nullptr)
	, _selectedRect(new QGraphicsRectItem())
	, _authority(Authority::NUL)
{
	reset();

	HDC desktopDc = GetDC(NULL);
	if (nullptr != desktopDc)
	{
		_fXRatio = GetDeviceCaps(desktopDc, LOGPIXELSX) * 10.0 / 254;
		_fYRatio = GetDeviceCaps(desktopDc, LOGPIXELSY) * 10.0 / 254;
		ReleaseDC(NULL, desktopDc);	// 不释放会每次构造泄漏一个 DC
	}

	// 取不到屏幕 dpi 时兜底成 96dpi，否则 mm2Pix/pix2mm 会除零得到 inf
	if (_fXRatio <= 0.0) _fXRatio = 96.0 * 10.0 / 254;
	if (_fYRatio <= 0.0) _fYRatio = 96.0 * 10.0 / 254;

	_selectedRect->setPen(QPen(Qt::black, 1, Qt::PenStyle::DashLine));
	_selectedRect->setRect(QRect(-1, -1, -1, -1));

	_fullView = new QGraphicsView(_scene);

	_fullView->setStyleSheet(R"(
    QWidget{
        background-color:rgb(240, 240, 240);
        border:none;
    }
)");
	// 纯背景视图：不滚动、不要边框，否则滚动条会出现在窗口四周的空白区
	_fullView->setFrameShape(QFrame::NoFrame);
	_fullView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	_fullView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

	_undoStack = new QUndoStack(this);

	createRemotePrint(AppData::instance().remoteDataFrm);
}

PrinterPrivate::~PrinterPrivate()
{
	// _fullView 是 new 出来的（无父对象），且内部持有 _scene 指针：
	// 必须先销毁 view，再销毁 scene，否则 view 里的悬垂 scene 会在其析构时被访问
	delete _fullView;
	_fullView = nullptr;

	delete _scene;
	_scene = nullptr;

	// _selectedRect 无父对象，reset() 不会删它
	delete _selectedRect;
	_selectedRect = nullptr;
}

void PrinterPrivate::createRemotePrint(const QString& cate)
{
	_remotePrintPtr = RemotePrintFac::CreateRemotePrint(this,cate);
}

bool PrinterPrivate::openFile(const QString& customer, const QString& pol, const QString& labelType)
{
	reset();


	AppData::instance().customerId = customer;
	AppData::instance().pol = pol;
	AppData::instance().packageType = labelType;

	LabelService srv;

	std::string customer_ = std::string(customer.toUtf8());
	std::string pol_ = std::string(pol.toUtf8());
	std::string labelType_ = std::string(labelType.toUtf8());

	std::string fmt = srv.loadLabelFmt(customer_, pol_, labelType_);
	QString jsonStr = QString::fromUtf8(fmt.c_str());
	if (jsonStr.isEmpty())  return false;

	QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonStr.toUtf8());
	if (jsonDoc.isNull() || !jsonDoc.isObject())
	{
		// 模板不是合法 JSON：继续下去会得到 0×0 纸张，下游除零/画空白页
		qWarning("openFile: 模板 JSON 解析失败（customer=%s pol=%s type=%s）",
			qPrintable(customer), qPrintable(pol), qPrintable(labelType));
		return false;
	}

	QJsonObject jsonObj = jsonDoc.object();

	jsonObj >> _paperSize;

	if (_paperSize.width <= 0.0 || _paperSize.height <= 0.0)
	{
		qWarning("openFile: 模板纸张尺寸非法（%f x %f mm），已回退 70x50",
			_paperSize.width, _paperSize.height);
		_paperSize.width = 70.0;
		_paperSize.height = 50.0;
	}

	if (jsonObj.contains("Orientation"))
	{
		_orientation = jsonObj["Orientation"].toString() == "Portrait" ? QPrinter::Portrait : QPrinter::Landscape;
	}
	else
	{
		_orientation = QPrinter::Portrait;
	}

	QJsonArray jsonArr = jsonObj["printItems"].toArray();

	PrintItem* printItem = nullptr;
	for (auto it = jsonArr.begin(); it != jsonArr.end(); it++)
	{
		PrintItemData printItemData;
		QJsonObject obj = it->toObject();
		obj >> printItemData;
		printItem = addPrintItem(printItemData.itemCate, false);
		if (nullptr == printItem)
		{
			// 旧版本模板或手改坏的模板：跳过这个元素，别让整份模板打不开
			qWarning("openFile: unsupported item cate %d, skipped", static_cast<int>(printItemData.itemCate));
			continue;
		}

		printItem->setPrintItemData(&printItemData);
		printItem->updateBarcodeAndDisplayContent();
	}

	return true;
}

bool PrinterPrivate::saveFile(const QString& customer, const QString& pol, const QString& labelType)
{
	QJsonObject jsonObj;

	jsonObj << _paperSize;

	jsonObj["Orientation"] = _orientation == QPrinter::Portrait ? "Portrait" : "Landscape";

	QJsonArray printItemArray;

	// _scene->items() 按 Z 序降序返回（最上层在前），而打印是按元素创建顺序绘制的。
	// 这里反转成创建顺序，否则每存一次再打开一次，重叠元素的上下关系就翻一次。
	QList<PrintItem*> printItems;
	for (auto item : _scene->items())
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;	// 选择框等非打印元素
		printItems.prepend(printItem);
	}

	for (PrintItem* printItem : printItems)
	{
		QJsonObject obj;
		obj << *(printItem->getPrintItemData());
		printItemArray.append(obj);
	}
	jsonObj.insert("printItems", printItemArray);

	QJsonDocument jsonDoc(jsonObj);
	QByteArray byteArr = jsonDoc.toJson(QJsonDocument::Compact);

	LabelFmt labelFmt;
	labelFmt.customerCode = std::string(customer.toUtf8());
	labelFmt.pol = std::string(pol.toUtf8());
	labelFmt.labelType = std::string(labelType.toUtf8());
	labelFmt.fmt = std::string(byteArr);
	labelFmt.lastModifyUser = std::string(AppData::instance().userID.toUtf8());
	labelFmt.lastModifyTime = std::string(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toUtf8());

	LabelService srv;
	bool bRet = srv.saveLabelFmt(labelFmt);

	_isModify = !bRet;

	return bRet;
}

void PrinterPrivate::reset()
{
	_paperSize.width = 70.0;
	_paperSize.height = 50.0;

	// 先清除 undo stack，让其中的命令处理 item 生命周期
	if (nullptr != _undoStack)
	{
		_undoStack->clear();
	}

	// 再清理 scene 中剩余的 item（不在 undo stack 中的）
	for (auto item : _scene->items())
	{
		// 拖框用的橡皮筋是成员裸指针，删掉它 _selectedRect 就成了悬垂指针
		if (item == _selectedRect)
		{
			_scene->removeItem(_selectedRect);
			_selectedRect->setRect(QRect(-1, -1, -1, -1));
			continue;
		}

		_scene->removeItem(item);
		delete item;
	}
	_scene->update();

	// 元素都删了，当前操作对象必须置空，否则后续鼠标事件会访问已释放对象
	_currentPrintItem = nullptr;
	_state = ItemCate::NUL;

	_isModify = false;
}

int PrinterPrivate::mm2Pix(double mm, Direction dir) const
{
	if (dir == Direction::H)
	{
		return round(mm * _fXRatio);
	}
	else
	{
		return round(mm * _fYRatio);
	}
}

double  PrinterPrivate::pix2mm(double pix, Direction dir) const
{
	const double ratio = (dir == Direction::H) ? _fXRatio : _fYRatio;
	if (ratio <= 0.0) return 0.0;	// 构造早期/取 dpi 失败时不能除零

	return pix / ratio;
}

int PrinterPrivate::printerDpi() const
{
	// PrinterDevice::dpi() 返回驱动上报的分辨率；_mmToDot 与它同源（resolution/25.4）
	return _printerDevice.dpi();
}

PrintItem* PrinterPrivate::addPrintItem(ItemCate cate, bool undoable)
{
	PrintItem* printItem = PrintItemRegistry::create(cate);
	if (nullptr == printItem) return nullptr;

	int id = 0;

	for (const auto& item : _scene->items())
	{
		auto* existItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == existItem) continue;	// 选择框等非打印元素
		if (existItem->getId() > id)
		{
			id = existItem->getId();
		}
	}

	printItem->setId(id + 1);

	emit addPintItemSignal(printItem);

	if (undoable)
	{
		_undoStack->push(new AddCommand(_scene, printItem));
		_isModify = true;
	}
	else
	{
		// 交互式插入：先落到场景里让用户画，确认内容后才由 commitAddItem 记入撤销栈。
		// 这样中途取消（initContent 返回空）时没有任何命令持有这个指针。
		_scene->addItem(printItem);
	}

	return printItem;
}

void PrinterPrivate::commitAddItem(PrintItem* printItem)
{
	if (nullptr == printItem) return;

	// 元素已经在场景里，AddCommand::redo() 不会重复 addItem
	_undoStack->push(new AddCommand(_scene, printItem));
	_isModify = true;
}

QList<QGraphicsItem*> PrinterPrivate::selectedItems() const
{
	return _scene->items(_selectedRect->rect());
}

QVector<QRectF> PrinterPrivate::selectedRects() const
{
	QVector<QRectF> rects;
	auto items = _scene->selectedItems();
	for (const auto& item : items)
	{
		// 场景里可能混入橡皮筋等非打印元素，强转会让 UB
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;

		rects.push_back(printItem->rect());
	}
	return rects;
}

QRectF PrinterPrivate::selectedRectByAlignment(Qt::Alignment alignment) const
{
	static const QHash<Qt::Alignment, std::function<bool(const QRectF&, const QRectF&)>> _comparators = {
		{Qt::AlignLeft,   [](const QRectF& ret, const QRectF& r) { return ret.left() > r.left(); }},
		{Qt::AlignRight,  [](const QRectF& ret, const QRectF& r) { return ret.right() < r.right(); }},
		{Qt::AlignTop,    [](const QRectF& ret, const QRectF& r) { return ret.top() > r.top(); }},
		{Qt::AlignBottom, [](const QRectF& ret, const QRectF& r) { return ret.bottom() < r.bottom(); }},
	};

	auto it = _comparators.find(alignment);
	if (it == _comparators.end()) return {};

	QRectF ret;
	const auto& cmp = it.value();
	for (auto&& rect : selectedRects())
	{
		if (ret.isEmpty() || cmp(ret, rect))
			ret = rect;
	}
	return ret;
}

void PrinterPrivate::rectAlign(std::function<void(QRectF& rect)> func)
{
	auto items = _scene->selectedItems();
	QRectF oldRect, newRect;

	QVector<RectCommandItem_t> cmdItems;

	for (const auto& item : items)
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;

		oldRect = newRect = printItem->rect();
		func(newRect);
		cmdItems.push_back({ printItem, oldRect, newRect });
	}

	if (!cmdItems.isEmpty())
	{
		RectCommand* cmd = new RectCommand(_scene, cmdItems);
		_undoStack->push(cmd);
		_isModify = true;
	}
}

void  PrinterPrivate::alignLeft()
{
	auto&& rectLeft = selectedRectByAlignment(Qt::AlignLeft);
	if (rectLeft.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveLeft(rectLeft.left());
		});
}

void PrinterPrivate::alignHCenter()
{
	auto items = _scene->selectedItems();
	if (items.size() == 1)
	{
		auto* printItem = dynamic_cast<PrintItem*>(items.at(0));
		if (nullptr != printItem)
		{
			moveOne2HCenter(printItem);
			return;
		}
	}

	auto&& rectTop = selectedRectByAlignment(Qt::AlignTop);
	if (rectTop.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveCenter(QPointF(rectTop.center().x(), rect.center().y()));
		});
}

void  PrinterPrivate::moveOne2HCenter(PrintItem* item)
{
	QRectF rect = item->rect();
	rect.moveCenter(QPointF(_scene->sceneRect().center().x(), rect.center().y()));
	item->setRect(rect);
	_isModify = true;
	_scene->update();
}

void PrinterPrivate::alignRight()
{
	auto&& rectRight = selectedRectByAlignment(Qt::AlignRight);
	if (rectRight.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveRight(rectRight.right());
		});
}

void PrinterPrivate::alignTop()
{
	auto&& rectTop = selectedRectByAlignment(Qt::AlignTop);
	if (rectTop.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveTop(rectTop.top());
		});
}

void PrinterPrivate::alignVCenter()
{
	auto items = _scene->selectedItems();
	if (items.size() == 1)
	{
		auto* printItem = dynamic_cast<PrintItem*>(items.at(0));
		if (nullptr != printItem)
		{
			moveOne2VCenter(printItem);
			return;
		}
	}

	auto&& rectTop = selectedRectByAlignment(Qt::AlignTop);
	if (rectTop.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveCenter(QPointF(rect.center().x(), rectTop.center().y()));
		});
}

void  PrinterPrivate::moveOne2VCenter(PrintItem* item)
{
	QRectF rect = item->rect();
	rect.moveCenter(QPointF(rect.center().x(), _scene->sceneRect().center().y()));
	item->setRect(rect);
	_isModify = true;
	_scene->update();
}

void PrinterPrivate::alignBottom()
{
	auto&& rectBottom = selectedRectByAlignment(Qt::AlignBottom);
	if (rectBottom.isEmpty()) return;

	rectAlign([&](QRectF& rect) {
		rect.moveBottom(rectBottom.bottom());
		});
}

void PrinterPrivate::rectPos(std::function<void(QRectF& rect)> func)
{
	QRectF oldRect, newRect;
	QVector<RectCommandItem_t> cmdItems;
	for (const auto& item : _scene->selectedItems())
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;

		newRect = oldRect = printItem->rect();
		func(newRect);
		cmdItems.push_back({ printItem, oldRect, newRect });
	}
	if (!cmdItems.isEmpty())
	{
		RectCommand* cmd = new RectCommand(_scene, cmdItems);
		_undoStack->push(cmd);
		_isModify = true;
	}
}

void PrinterPrivate::setLeftPos(double pos)
{
	// 元素几何就是设计像素，mm2Pix 的结果直接用，不再乘视图缩放
	double left = mm2Pix(pos, Direction::H);
	rectPos([&](QRectF& rect) {
		double offset = rect.left() - left;
		rect.setLeft(left);
		rect.setRight(rect.right() - offset);
		});
}

void PrinterPrivate::setTopPos(double pos)
{
	double top = mm2Pix(pos, Direction::V);

	rectPos([&](QRectF& rect) {
		double offset = rect.top() - top;
		rect.setTop(top);
		rect.setBottom(rect.bottom() - offset);
		});
}

void PrinterPrivate::setWidth(double width)
{
	double w = mm2Pix(width, Direction::H);

	rectPos([&](QRectF& rect) {
		double offset = rect.width() - w;
		rect.setRight(rect.right() - offset);
		});
}

void PrinterPrivate::setHeight(double height)
{
	double h = mm2Pix(height, Direction::V);
	rectPos([&](QRectF& rect) {
		double offset = rect.height() - h;
		rect.setBottom(rect.bottom() - offset);
		});
}

void PrinterPrivate::distribute(std::function<void(QVector<ItemRect>&)> fnSort, std::function<void(QRectF& currRect, const QRectF& prevRect)> fnPos)
{
	auto items = _scene->selectedItems();
	if (items.size() <= 2) return;


	QVector<ItemRect> itemRects;
	for (const auto& item : items)
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;

		itemRects.push_back({ printItem, printItem->rect() });
	}

	// 有效元素不足 3 个时分布没意义（下面还要除以 size-1）
	if (itemRects.size() <= 2) return;

	fnSort(itemRects);

	QVector<RectCommandItem_t> cmdItems;
	QRectF oldRect, newRect;
	for (size_t i = 1, length = itemRects.size() - 1; i < length; i++)
	{
		newRect = oldRect = itemRects[i].rect;
		fnPos(newRect, itemRects[i - 1].rect);
		cmdItems.push_back({ itemRects[i].item, oldRect, newRect });
	}
	if (!cmdItems.isEmpty())
	{
		RectCommand* cmd = new RectCommand(_scene, cmdItems);
		_undoStack->push(cmd);
		_isModify = true;
	}
}


void PrinterPrivate::hDistribute()
{
	qreal left = 0.0;
	qreal right = 0.0;
	qreal space = 0.0;

	auto fnSort = [&](QVector<ItemRect>& itemRects)
		{
			qSort(itemRects.begin(), itemRects.end(), [](const ItemRect& a, const ItemRect& b) {
				return a.rect.left() < b.rect.left();
				});

			left = itemRects.front().rect.left();
			right = itemRects.back().rect.right();
			qreal total = 0.0;
			for (const auto& item : itemRects)
			{
				total += item.rect.width();
			}

			space = (right - left - total) / (itemRects.size() - 1);
		};

	auto fnPos = [&](QRectF& currRect, const QRectF& prevRect)
		{
			qreal  offset = prevRect.right() + space;
			currRect.moveLeft(offset);
		};

	distribute(fnSort, fnPos);
}

void PrinterPrivate::vDistribute()
{
	qreal top = 0.0;
	qreal bottom = 0.0;
	qreal space = 0.0;

	auto fnSort = [&](QVector<ItemRect>& itemRects)
		{
			qSort(itemRects.begin(), itemRects.end(), [](const ItemRect& a, const ItemRect& b) {
				return a.rect.top() < b.rect.top();
				});

			top = itemRects.front().rect.top();
			bottom = itemRects.back().rect.bottom();
			qreal total = 0.0;
			for (const auto& item: itemRects)
			{
				total += item.rect.height();
			}
			space = (bottom - top - total) / (itemRects.size() - 1);
		};

	auto fnPos = [&](QRectF& currRect, const QRectF& prevRect)
		{
			qreal  offset = prevRect.bottom() + space;
			currRect.moveTop(offset);
		};

	distribute(fnSort, fnPos);
}

void PrinterPrivate::rotate(double angle)
{
	QVector<RotateCommandItem_t> cmdItems;
	auto items = _scene->selectedItems();
	for (const auto& item : items)
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem) continue;

		cmdItems.push_back({ printItem, item->rotation(), angle });
	}
	if (!cmdItems.isEmpty())
	{
		RotateCommand* cmd = new RotateCommand(_scene, cmdItems);
		_undoStack->push(cmd);
		_isModify = true;
	}
}

bool PrinterPrivate::isModify() const
{	
	return _isModify && !_scene->items().isEmpty();
}



bool PrinterPrivate::getCustPolByWo(const QString& woId, QString& customId, QString& pol)
{
	customId = "CUR0042-11";
	pol = "VN";
	return true;
}


bool PrinterPrivate::_updateByRecord(const QString& strJson, DepGraph& deps, QString& err)
{
	const QJsonObject jsonObj = QJsonDocument::fromJson(strJson.toUtf8()).object();
	if (jsonObj.isEmpty())
	{
		// 记录不存在或 label 为空：没有任何数据源可更新，硬打只会把上一张的残留内容打出去
		err = "打印数据为空，打印记录可能已被删除";
		return false;
	}

	if (jsonObj.contains("PackageType")   && jsonObj.contains("CustomerId"))
	{
		QString CustomerId = jsonObj["CustomerId"].toString();
		QString PackageType = jsonObj["PackageType"].toString();

		QString pkgType = AppData::instance().packageType;
		
		if (CustomerId != AppData::instance().customerId ||
			PackageType != AppData::instance().pkgTypeMapper[pkgType])
		{
			err = QString("打印标签与模板不符,请打开%1,%2的模板").arg(CustomerId).arg(PackageType);
			return false;
		}
	}


	for (const auto& item : PrintItem::getPrintItems())
	{
		QString itemErr;

		// 返回值是"内容是否变化"，false 只是没变，不是失败
		if (item->updateDataFrmSource(jsonObj, itemErr))
		{
			deps.seed(item->getId());
		}

		// 字段映射不到就不能继续：会拿上一张的旧内容打出去
		if (!itemErr.isEmpty())
		{
			err = QString("标签元素（ID %1）数据映射失败：%2").arg(item->getId()).arg(itemErr);
			return false;
		}
	}

	deps.propagate();
	return true;
}


QString PrinterPrivate::_printByRecord(const QString& strJson)
{
	DepGraph deps;
	deps.build();

	QString err;
	if (!_updateByRecord(strJson, deps, err)) return err;

	PrintJob job(this);
	if (!job.isValid()) return "打印机初始化失败，请检查默认打印机是否为标签打印机";
	if (!job.printPage()) return "打印机打印失败";

	return "";
}


QString PrinterPrivate::printById(int id)
{
	LabelPrintRecordService srv;
	const LabelPrintRecord& record = srv.getPrintRecordId(id);
	if (record.label.empty())
	{
		return QString("未找到 ID 为 %1 的打印记录，无法补打").arg(id);
	}

	// label 是服务端写进库的 UTF-8 JSON，按 Latin-1 构造会把中文内容变成乱码
	return _printByRecord(QString::fromUtf8(record.label.c_str()));
}

QString PrinterPrivate::printByTrxGuid(const QString& trxGuid)
{
	LabelPrintRecordService srv;
	std::string strTrxGuid = std::string(trxGuid.toUtf8());
	const auto& records = srv.getPrintRecordByTrxGuid(strTrxGuid);
	if (records.empty())
	{
		return "未找到该交易ID的打印记录";
	}

	// 整批合成一个打印作业：作业内用 newPage 逐页推进，只在最后走一次纸。
	// 原来每张一次 print()/EndDoc，POSTEK 驱动每次作业结束都要走纸定位,
	// 机械回差逐张累积，正是"越打越偏、最后打在缝隙上"的成因。
	DepGraph deps;
	deps.build();

	PrintJob job(this);
	if (!job.isValid()) return "打印机初始化失败，请检查默认打印机是否为标签打印机";

	QString err;
	int seq = 0;
	for (const auto& r : records)
	{
		++seq;
		if (!_updateByRecord(QString::fromUtf8(r.label.c_str()), deps, err)) return err;
		if (!job.printPage()) return QString("打印机打印失败，第 %1 张").arg(seq);
	}

	return "";
}

void PrinterPrivate::printEndLabel(const QString& lineID, const QString& pkgType, const QString& woID)
{
#ifdef DEBUG
	int w = mm2Pix(_paperSize.width, Direction::H);
	int h = mm2Pix(_paperSize.height, Direction::V);
	QPixmap pixmap(w, h);

	QPainter painter(&pixmap);
	painter.drawText(QPointF(10, 30), lineID);
	painter.drawText(QPointF(10, 60), pkgType);
	painter.drawText(QPointF(10, 90), woID);
	painter.drawText(QPointF(10, 120), "打印完成");
	painter.end();	// 必须先结束绘画再保存，否则 paint device 仍被占用

	QString dateTime = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");
	QDir().mkpath(QCoreApplication::applicationDirPath() + "/LabelImg");
	QString filePath = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/LabelImg/" + dateTime + ".png");

	if (!pixmap.save(filePath))
	{
		qWarning("保存调试图片失败：%s", qPrintable(filePath));
	}

#else
	auto printer = _printerDevice.printer();
	if (nullptr == printer) return;

	// 结束标签可能是独立调用（前面没有 print()），这里自己保证纸张与模板一致
	_applyPrintPageSize();

	QPainter painter;

	if (!painter.begin(printer)) return;

	if (_orientation == QPrinter::Landscape)
	{
		const QRectF page = printer->pageRect(QPrinter::DevicePixel);

		// 关键：逆时针转90°，然后平移到可视区域
		painter.translate(0, page.height());   // 平移原点
		painter.rotate(-90.0);                 // 逆时针旋转90°
	}

	painter.setFont(QFont("Arial", 12));

	painter.drawText(QPointF(10, 60), lineID);
	painter.drawText(QPointF(10, 120), pkgType);
	painter.drawText(QPointF(10, 180), woID);
	painter.drawText(QPointF(10, 240), "打印完成");

	painter.end();

#endif // DEBUG
}

void PrinterPrivate::printRemote()
{
	if (_printerDevice.isNull())
	{
		QMessageBox::critical(NULL, "Error", "是否没安装打印机?");
		return;
	}

	if (!_remotePrintPtr)
	{
		QMessageBox::critical(NULL, "Error", "远程打印未初始化，请检查 cfg.ini 中的 REMOTE_DATA_FRM 配置");
		return;
	}

	_remotePrintPtr->print();
}

bool PrinterPrivate::print()
{
	PrintJob job(this);
	if (!job.isValid()) return false;

	return job.printPage();
}


// ---------------------------------------------------------------- PrintJob

PrinterPrivate::PrintJob::PrintJob(PrinterPrivate* pp)
	: _pp(pp)
{
#ifdef DEBUG
	// 调试构建不打开打印机：printPage() 直接导出 PNG，与原 print() 的 DEBUG 行为一致
	_valid = (pp != nullptr);
#else
	if (nullptr == pp) return;

	_painter = new QPainter;
	_valid = _begin();
	if (!_valid)
	{
		delete _painter;
		_painter = nullptr;
	}
#endif
}

PrinterPrivate::PrintJob::~PrintJob()
{
	if (_painter)
	{
		if (_painter->isActive()) _painter->end();
		delete _painter;
	}
}

bool PrinterPrivate::PrintJob::_begin()
{
	auto* printer = _pp->_printerDevice.printer();
	if (nullptr == printer) return false;

	if (!_pp->_applyPrintPageSize()) return false;

	if (!_painter->begin(printer)) return false;

	// 驱动可能忽略自定义纸张（回落到 A4 或驱动里当前选中的规格）。一旦回落，
	// 坐标按模板算、走纸按驱动算，必然错位。这里先留一条日志，现场能直接
	// 判断是驱动纸张没配对，还是模板本身的问题。
	const bool landscape = (_pp->_orientation == QPrinter::Landscape);
	const QSizeF want(landscape ? _pp->_paperSize.height : _pp->_paperSize.width,
					  landscape ? _pp->_paperSize.width : _pp->_paperSize.height);
	const QSizeF actual = printer->pageRect(QPrinter::Millimeter).size();

	if (qAbs(actual.width() - want.width()) > 1.0 || qAbs(actual.height() - want.height()) > 1.0)
	{
		qWarning("打印页面与模板不一致：模板 %.1f x %.1f mm，驱动 %.1f x %.1f mm（dpi=%d）。"
				 "请检查打印机首选项里的纸张尺寸与介质类型；POSTEK G-3106 应为 300dpi。",
				 want.width(), want.height(), actual.width(), actual.height(),
				 printer->resolution());
	}

	return true;
}

bool PrinterPrivate::PrintJob::printPage()
{
	if (!_valid) return false;

#ifdef DEBUG
	// 调试构建只出图、不驱动打印机：批量跑的时候看生成的位图即可，
	// 避免调试期间误出纸。要真实打印请用 Release 构建
	const int w = _pp->mm2Pix(_pp->_paperSize.width, Direction::H);
	const int h = _pp->mm2Pix(_pp->_paperSize.height, Direction::V);

	// 元素几何就是设计像素，w×h 即纸张的设计像素尺寸，直接出图
	QPixmap pixmap = PrintItem::getPixmap(w, h);

	const QString dirPath = QCoreApplication::applicationDirPath() + "/LabelImg";
	QDir().mkpath(dirPath);

	const QString dateTime = QDateTime::currentDateTime().toString("yyyyMMddhhmmsszzz");
	const QString filePath = QDir::cleanPath(
		dirPath + QString("/%1_%2.png").arg(dateTime).arg(++_pageIndex));

	// 存图失败不中断批量流程
	if (!pixmap.save(filePath))
	{
		qWarning("保存调试图片失败：%s", qPrintable(filePath));
	}
	return true;
#else
	auto* printer = _pp->_printerDevice.printer();
	if (nullptr == printer) return false;

	if (!_firstPage)
	{
		// 作业内换页：只在作业结束时走一次纸，不再每张 StartDoc/EndDoc
		if (!printer->newPage()) return false;
	}
	_firstPage = false;
	++_pageIndex;

	// newPage 之后不能依赖上一页的变换状态，每页重新设置一次。
	// 用 setTransform 而不是 resetTransform：后者会连 viewport/window 一起清掉，
	// 会把 QPrinter 的 DPI 映射一起重置。
	_painter->setTransform(QTransform());

	if (_pp->_orientation == QPrinter::Landscape)
	{
		// 模板里的 _paperSize 是设计区尺寸；横向时物理纸张已在 _applyPrintPageSize()
		// 里交换过，这里只需把内容逆时针转 90° 画上去。
		const QRectF page = printer->pageRect(QPrinter::DevicePixel);
		_painter->translate(0, page.height());
		_painter->rotate(-90.0);
	}

	_pp->_drawCurrentPage(*_painter);
	return true;
#endif
}


bool PrinterPrivate::_applyPrintPageSize()
{
	if (_printerDevice.isNull()) return false;

	const bool landscape = (_orientation == QPrinter::Landscape);
	const double w = landscape ? _paperSize.height : _paperSize.width;
	const double h = landscape ? _paperSize.width : _paperSize.height;

	return _printerDevice.setPaperSize(w, h);
}


void PrinterPrivate::_drawCurrentPage(QPainter& painter)
{
	const double mm2Dot = _printerDevice.mm2Dot();

	// 元素几何是设计像素（不含视图缩放），只需乘 打印点/设计像素 的比例
	PrintItem::drawItem2Painter(painter, mm2Dot / _fXRatio, mm2Dot / _fYRatio);
}
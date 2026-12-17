#include "Printer.h"

#include <QMessageBox>
#include <QAction>
#include <QApplication>
#include <QEventLoop>
#include <QMouseEvent>
#include <QDebug>
#include <QGraphicsView>
#include <algorithm>
#include <cmath>

#include "PrinterPrivate.h"
#include "PrintItem.h"
#include "PrintItemRegistry.h"
#include "View/PropertySetDlg.h"
#include "View/PropertyBarCodeSetDlg.h"
#include "View/PropertyQRSetDlg.h"
#include "PrintBarcodeItem.h"
#include "View/FileDlg.h"
#include "AppData/AppData.h"
#include "View/WoInputDlg.h"
#include "View/PrintLogDlg.h"
#include "View/LineLabelDlg.h"
#include "AppEvent/AppEvent.hpp"
#include "View/PwdDlg.h"
#include "Utils.hpp"
#include <QJsonDocument>
#include <QInputDialog>
#include "View/RectPropertySetDlg.h"
#include "AppInit/AppInit.h"
#include "View/PaperSizeDlg.h"
#include "View/AboutDlg.h"
#include "View/KeyMapDlg.h"
#include "Print/RemotePrint/IRemotePrint.h"

#include "undo/RectCommand.h"
#include "undo/ContentCommand.h"
#include "undo/PaperCommand.h"
#include "undo/AddCommand.h"
#include "undo/RemoveCommand.h"

#pragma execution_character_set("utf-8")

Printer::Printer(QWidget* parent) : QMainWindow(parent), _printPrivate(std::make_unique<PrinterPrivate>())
{
	ui.setupUi(this);

	_printPrivate->_fullView->setParent(ui.centralWidget);
	_printPrivate->_fullView->lower();

	_initSetToolBar();

	_initStyle();
	_init();

	showMaximized();

	AppData::instance().mainWidget = this;
}

Printer::~Printer()
{
	// 全局裸指针指向本窗口：退出时必须复位，否则异步的远程打印还会拿它当父窗口
	if (AppData::instance().mainWidget == this)
	{
		AppData::instance().mainWidget = nullptr;
	}
}

void Printer::resizeEvent(QResizeEvent* event)
{
	QMainWindow::resizeEvent(event);
	_zoomPaper();

	_printPrivate->_fullView->setFixedSize(ui.centralWidget->size());
}

void Printer::closeEvent(QCloseEvent* e)
{
	if (_printPrivate->isModify())
	{
		// 三按钮：Yes 保存、No 丢弃、Cancel 取消关闭（原来只有 Yes/No，
		// 用户想先看看再决定时只能被迫二选一）
		const auto ret =
		    QMessageBox::question(this, "提示", "文件已修改，是否保存？",
		                          QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes);

		if (QMessageBox::Cancel == ret)
		{
			e->ignore();
			return;
		}

		if (QMessageBox::Yes == ret)
		{
			on_action_save_triggered();

			// 保存失败（网络/权限/服务端拒绝）时不要关窗口，否则改动直接丢失
			if (_printPrivate->isModify())
			{
				e->ignore();
				return;
			}
		}
	}
	e->accept();
}

void Printer::_initStyle()
{
	QFile file(":/src/res/style/appStyle.qss");
	if (file.open(QFile::ReadOnly))
	{
		QTextStream stream(&file);
		stream.setCodec("UTF-8");
		QString style = stream.readAll();
		file.close();
		this->setStyleSheet(style);
	}
}

void Printer::_initUIState()
{
	QPrinter::Orientation orientation = _printPrivate->_orientation;
	ui.radioButton_Portrait->setChecked(QPrinter::Portrait == orientation);
	ui.radioButton_Landscape->setChecked(QPrinter::Landscape == orientation);
	ui.action_print_emptyPage->setChecked(AppData::instance().printEmptyPage);
	ui.action_print_sample->setChecked(AppData::instance().printSample);
	ui.action_print_content->setChecked(AppData::instance().savePrintContent);
	ui.lineEdit_id->setEnabled(false);
}

void Printer::_initConnections()
{
	// GraphicsView signals
	connect(ui.graphicsView, &MyPrintView::mousePressSignal, this, &Printer::_printViewMousePressEvent);
	connect(ui.graphicsView, &MyPrintView::mouseMoveSignal, this, &Printer::_printViewMouseMoveEvent);
	connect(ui.graphicsView, &MyPrintView::mouseReleaseSignal, this, &Printer::_printViewMouseReleaseEvent);
	connect(ui.graphicsView, &MyPrintView::deleteSignal, this, &Printer::_printViewDelete);
	connect(ui.graphicsView, &MyPrintView::copySignal, this, &Printer::_printViewCopy);
	connect(ui.graphicsView, &MyPrintView::pasteSignal, this, &Printer::_printViewPaste);
	connect(ui.graphicsView, &MyPrintView::selectAllSignal, this, &Printer::_printViewSelectAll);
	connect(ui.graphicsView, &MyPrintView::escSignal, this, &Printer::_printViewEsc);
	connect(ui.graphicsView, &MyPrintView::keyRightSignal, this, &Printer::_printViewKeyRight);
	connect(ui.graphicsView, &MyPrintView::keyUpSignal, this, &Printer::_printViewKeyUp);
	connect(ui.graphicsView, &MyPrintView::keyDownSignal, this, &Printer::_printViewKeyDown);
	connect(ui.graphicsView, &MyPrintView::keyLeftSignal, this, &Printer::_printViewKeyLeft);
	connect(ui.graphicsView, &MyPrintView::undoSignal, this, &Printer::on_action_undo_triggered);
	connect(ui.graphicsView, &MyPrintView::redoSignal, this, &Printer::on_action_redo_triggered);
	connect(ui.graphicsView, &MyPrintView::saveSignal, this, &Printer::on_action_save_triggered);

	// PrinterPrivate signals
	connect(_printPrivate.get(), &PrinterPrivate::addPintItemSignal, this, &Printer::_itemAdd);
	connect(_printPrivate->_undoStack, &QUndoStack::indexChanged, this, [&](int) {
		ui.action_undo->setEnabled(_printPrivate->_undoStack->canUndo());
		ui.action_redo->setEnabled(_printPrivate->_undoStack->canRedo());
	});

	// AppEvent signals
	// 第三参必须是 this：AppEvent 是全局单例，不指定接收者的话，本窗口销毁后
	// 回调仍会触发，lambda 里的 this 已是野指针
	connect(AppEvent::instance(), &AppEvent::printSignal, this, [this](int id) {
		QString errMsg = _printPrivate->printById(id);
		if (!errMsg.isEmpty())
		{
			QMessageBox::critical(this, "Error", errMsg);
			return;
		}
		_printPrivate->_scene->update();
	});
	connect(AppEvent::instance(), &AppEvent::openFile, this,
	        [this](const QString& custID, const QString& pol, const QString& pkgType) { _open(custID, pol, pkgType); });

	// Orientation
	connect(ui.radioButton_Portrait, &QRadioButton::clicked, this, [&](bool checked) {
		if (checked)
		{
			_printPrivate->_orientation = QPrinter::Portrait;
			_printPrivate->_isModify = true;
		}
	});
	connect(ui.radioButton_Landscape, &QRadioButton::clicked, this, [&](bool checked) {
		if (checked)
		{
			_printPrivate->_orientation = QPrinter::Landscape;
			_printPrivate->_isModify = true;
		}
	});

	// 说明：原 _queryUnPrintedTimer 每秒空转一次（函数体已被整段注释，只剩
	// _isPrinting = false），纯属白耗 CPU，已删除；恢复"自动取未打印标签"功能时
	// 再按需要新建定时器。
}

void Printer::_initStatusBar()
{
	_userStatus = new QLabel(this);
	_updateUserStatus();
	ui.statusBar->addWidget(_userStatus);

	_posStatus = new QLabel(this);
	_updatePosStatus(QPoint(0, 0));
	ui.statusBar->addWidget(_posStatus);

	_printerStatus = new QLabel(this);
	_printerStatus->setText(QString(" %1 (%2 dpi) ")
	                            .arg(_printPrivate->_printerDevice.printerName())
	                            .arg(_printPrivate->_printerDevice.dpi()));
	ui.statusBar->addWidget(_printerStatus);

	_fileInfo = new QLabel(this);
	_updateFileInfo();
	ui.statusBar->addWidget(_fileInfo);
}

void Printer::_init()
{
	if (_printPrivate->_printerDevice.isNull())
		QMessageBox::critical(this, "Error", "是否没安装打印机?");

	_initUIState();
	_initConnections();
	_initStatusBar();
	_initDataSourceMenu();

	_loadPrintItem();

	ui.graphicsView->setScene(_printPrivate->_scene);
	// 视图尺寸恒等于纸张的显示尺寸，永远不需要滚动；保留边框/滚动条只会
	// 让可视区比纸张小 1~2 像素，反过来又触发滚动条
	ui.graphicsView->setFrameShape(QFrame::NoFrame);
	ui.graphicsView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	ui.graphicsView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	// 场景是在 _loadPrintItem 之后才挂上的，这里再套一次缩放/场景矩形，
	// 避免第一次 show 之前的视图变换与场景不同步
	_zoomPaper();
	ui.graphicsView->setPrinter(this);
	ui.graphicsView->setRenderHint(QPainter::Antialiasing);
	ui.graphicsView->setFocus();

#ifndef DEBUG
	_updateAuthority();
#endif
}

void Printer::_initDataSourceMenu()
{
	QMenu* dataSourceMenu = new QMenu();

	QActionGroup* group = new QActionGroup(dataSourceMenu);

	QAction* mesDataSourceAct = new QAction("MES");
	mesDataSourceAct->setCheckable(true);
	group->addAction(mesDataSourceAct);

	QAction* edgecoreDataSourceAct = new QAction("EDGE_CORE");
	edgecoreDataSourceAct->setCheckable(true);
	group->addAction(edgecoreDataSourceAct);

	dataSourceMenu->addAction(mesDataSourceAct);
	dataSourceMenu->addSeparator();
	dataSourceMenu->addAction(edgecoreDataSourceAct);
	ui.action_dataSource->setMenu(dataSourceMenu);

	if (AppData::instance().remoteDataFrm == "MES")
	{
		mesDataSourceAct->setChecked(true);
	}
	else if (AppData::instance().remoteDataFrm == "EDGE_CORE")
	{
		edgecoreDataSourceAct->setChecked(true);
	}

	connect(dataSourceMenu, &QMenu::triggered, this, [&](QAction* action) {
		action->setChecked(true);
		_printPrivate->createRemotePrint(action->text());
		AppData::instance().remoteDataFrm = action->text();
		AppInit::saveCfg();
	});
}

void Printer::_initSetToolBar()
{
	ui.toolBar_set->addWidget(ui.widget_set);
}

void Printer::_updateUserStatus()
{
	_userStatus->setText(QString(" User: %1 ").arg(AppData::instance().userID));
}

void Printer::_updatePosStatus(const QPointF& scenePos)
{
	// 场景坐标就是设计像素，直接换 mm，不再除视图缩放
	_posStatus->setText(QString(" X=%1 mm  Y=%2 mm ")
	                        .arg(QString::number(_printPrivate->pix2mm(scenePos.x(), Direction::H), 'f', 2))
	                        .arg(QString::number(_printPrivate->pix2mm(scenePos.y(), Direction::V), 'f', 2)));
}

void Printer::_updateFileInfo()
{
	_fileInfo->setText(QString(" 客户代码:%1 出货地:%2 包装类型:%3 ")
	                       .arg(AppData::instance().customerId)
	                       .arg(AppData::instance().pol)
	                       .arg(AppData::instance().packageType));
}

void Printer::_loadPrintItem()
{
	_setPaperSize(_printPrivate->_paperSize.width, _printPrivate->_paperSize.height);
	_updateSelected(nullptr);
}

void Printer::_updateSelected(PrintItem* item)
{
	bool bEnable = item != nullptr && (_printPrivate->_authority == Authority::Intermediate ||
	                                   _printPrivate->_authority == Authority::Senior);

	ui.lineEdit_left->setEnabled(bEnable);
	ui.lineEdit_top->setEnabled(bEnable);
	ui.lineEdit_width->setEnabled(bEnable);
	ui.lineEdit_height->setEnabled(bEnable);

	if (item != nullptr)
	{
		// 场景坐标就是设计像素，直接换 mm，不再除视图缩放
		QRectF rect = item->mapRectToScene(item->rect());
		ui.lineEdit_left->setText(QString::number(_printPrivate->pix2mm(rect.left(), Direction::H), 'f', 2));
		ui.lineEdit_top->setText(QString::number(_printPrivate->pix2mm(rect.top(), Direction::V), 'f', 2));
		ui.lineEdit_width->setText(QString::number(_printPrivate->pix2mm(rect.width(), Direction::H), 'f', 2));
		ui.lineEdit_height->setText(QString::number(_printPrivate->pix2mm(rect.height(), Direction::V), 'f', 2));
		ui.lineEdit_id->setText(QString::number(item->getId()));
	}
	else
	{
		ui.lineEdit_left->setText("");
		ui.lineEdit_top->setText("");
		ui.lineEdit_width->setText("");
		ui.lineEdit_height->setText("");
		ui.lineEdit_id->setText("");
	}
}

void Printer::on_action_new_triggered()
{
	if (_printPrivate->isModify())
	{
		int ret = QMessageBox::question(this, "提示", "文件已修改是否要保存?");
		if (QMessageBox::Yes == ret)
		{
			on_action_save_triggered();
		}
	}
	_printPrivate->reset();
	_loadPrintItem();
}

void Printer::on_action_open_triggered()
{
	FileDlg dlg(false, this);
	dlg.setWindowTitle("打开");
	if (dlg.exec() != QDialog::Accepted)
		return;

	_open(dlg.customer, dlg.pol, dlg.labelType);
}

bool Printer::_open(const QString& custID, const QString& pol, const QString& pkgType)
{
	on_action_new_triggered();

	bool bRet = _printPrivate->openFile(custID, pol, pkgType);
	if (!bRet)
	{
		QMessageBox::critical(this, "错误", "打开失败!");
		return false;
	}

	ui.radioButton_Portrait->setChecked(QPrinter::Portrait == _printPrivate->_orientation);
	ui.radioButton_Landscape->setChecked(QPrinter::Landscape == _printPrivate->_orientation);

	_loadPrintItem();

	_updateFileInfo();

	_printPrivate->_isModify = false;

	_printPrivate->_undoStack->clear();

	_updateAuthority();

	return true;
}

void Printer::on_action_save_triggered()
{
	if (_printPrivate->_authority != Authority::Senior)
		return;

	FileDlg dlg(true, this);
	if (dlg.exec() != QDialog::Accepted)
		return;

	AppData::instance().customerId = dlg.customer;
	AppData::instance().pol = dlg.pol;
	AppData::instance().packageType = dlg.labelType;

	if (AppData::instance().customerId.isEmpty() || AppData::instance().pol.isEmpty() ||
	    AppData::instance().packageType.isEmpty())
	{
		QMessageBox::critical(this, "错误", "客户代码、出货地、包装类型不能为空！");
		return;
	}

	bool bRet = _printPrivate->saveFile(AppData::instance().customerId, AppData::instance().pol,
	                                    AppData::instance().packageType);
	if (bRet)
	{
		QMessageBox::information(this, "提示", "保存完成!");
	}
	else
	{
		QMessageBox::critical(this, "错误", "保存失败!");
	}

	_updateFileInfo();
}

void Printer::on_action_line_label_triggered()
{
	LineLabelDlg dlg(this);
	dlg.exec();
}

void Printer::on_action_print_emptyPage_triggered(bool triggered)
{
	AppData::instance().printEmptyPage = triggered;
	AppInit::saveCfg();
}

void Printer::on_action_print_sample_triggered(bool triggered)
{
	AppData::instance().printSample = triggered;
	AppInit::saveCfg();
}

void Printer::on_action_print_content_triggered(bool triggered)
{
	AppData::instance().savePrintContent = triggered;
	AppInit::saveCfg();
}

void Printer::on_action_print_triggered()
{
	if (_printPrivate->_printerDevice.isNull())
	{
		QMessageBox::critical(this, "Error", "是否没安装打印机?");
		return;
	}

	bool bRet = _printPrivate->print();
	if (!bRet)
	{
		QMessageBox::critical(this, "Error", "打印失败!");
	}
}

void Printer::on_action_print_remote_triggered()
{
	// 提交期间禁用打印按钮：一次提交会连续下发上百张标签，
	// 期间重复点击会再提交一整个批次（同一工单重复出纸）
	QAction* act = qobject_cast<QAction*>(sender());
	if (nullptr != act && !act->isEnabled())
		return; // 已在提交中

	if (nullptr != act)
		act->setEnabled(false);
	// 立刻把禁用态画出来；后续 printRemote() 内部的模态对话框也会继续处理事件
	qApp->processEvents(QEventLoop::ExcludeUserInputEvents);

	_printPrivate->printRemote();

	if (nullptr != act)
		act->setEnabled(true);
}

void Printer::on_action_repaint_triggered()
{
	QString trxGuid = QInputDialog::getText(this, "批量重打", "交易ID:");

	if (trxGuid.isEmpty())
		return;

	QString err = _printPrivate->printByTrxGuid(trxGuid);

	if (!err.isEmpty())
	{
		QMessageBox::critical(this, "错误", err);
	}
}

void Printer::on_action_print_log_triggered()
{
	if (_printPrivate->_printerDevice.isNull())
	{
		QMessageBox::critical(this, "Error", "是否没安装打印机?");
		return;
	}

	PrintLogDlg dlg(this);
	dlg.exec();
}

void Printer::on_action_barcode_triggered()
{
	_printPrivate->_state = ItemCate::Code128;
}

void Printer::on_action_qr_triggered()
{
	_printPrivate->_state = ItemCate::QR;
}

void Printer::on_action_text_triggered()
{
	_printPrivate->_state = ItemCate::TXT;
}

void Printer::on_action_img_triggered()
{
	_printPrivate->_state = ItemCate::IMG;
}

void Printer::on_action_line_triggered()
{
	_printPrivate->_state = ItemCate::LINE;
}

void Printer::on_action_circle_triggered()
{
	_printPrivate->_state = ItemCate::CIRCLE;
}
void Printer::on_action_rect_triggered()
{
	_printPrivate->_state = ItemCate::RECT;
}

void Printer::on_action_undo_triggered()
{
	_printPrivate->_undoStack->undo();
}

void Printer::on_action_redo_triggered()
{
	_printPrivate->_undoStack->redo();
}

void Printer::on_action_rotate_triggered()
{
	double fAngle = QInputDialog::getDouble(this, "设置", "旋转角度:");

	_printPrivate->rotate(fAngle);
}

void Printer::on_action_leftAlign_triggered()
{
	_printPrivate->alignLeft();
}

void Printer::on_action_hCenter_triggered()
{
	_printPrivate->alignHCenter();
}
void Printer::on_action_rightAlign_triggered()
{
	_printPrivate->alignRight();
}

void Printer::on_action_topAlign_triggered()
{
	_printPrivate->alignTop();
}

void Printer::on_action_vCenter_triggered()
{
	_printPrivate->alignVCenter();
}

void Printer::on_action_bottomAlign_triggered()
{
	_printPrivate->alignBottom();
}

void Printer::on_action_HDistribute_triggered()
{
	_printPrivate->hDistribute();
}

void Printer::on_action_VDistribute_triggered()
{
	_printPrivate->vDistribute();
}

void Printer::on_action_version_triggered()
{
	AboutDlg dlg(this);
	dlg.exec();
}

void Printer::on_action_key_map_triggered()
{
	KeyMapDlg dlg(this);
	dlg.exec();
}

void Printer::on_btn_paperSize_clicked()
{
	PaperSizeDlg dlg(_printPrivate->_paperSize.width, _printPrivate->_paperSize.height, this);
	if (QDialog::Accepted != dlg.exec())
		return;

	QSizeF oldSize(_printPrivate->_paperSize.width, _printPrivate->_paperSize.height);
	QSizeF newSize(dlg.width, dlg.height);

	PaperCommand* cmd = new PaperCommand(this, oldSize, newSize);
	_printPrivate->_undoStack->push(cmd);
	_printPrivate->_isModify = true;
}

void Printer::_setPaperSize(double width, double height)
{
	ui.btn_paperSize->setText(
	    QString(" %1 * %2 ").arg(QString::number(width, 'f', 2)).arg(QString::number(height, 'f', 2)));
	_printPrivate->_paperSize.width = width;
	_printPrivate->_paperSize.height = height;
	_zoomPaper();
}

void Printer::_zoomPaper()
{
	const QSize size = ui.centralWidget->size();

	// 纸张尺寸可能来自模板/用户输入，为 0 时下面会除零
	const int w = qMax(1, _printPrivate->mm2Pix(_printPrivate->_paperSize.width, Direction::H));
	const int h = qMax(1, _printPrivate->mm2Pix(_printPrivate->_paperSize.height, Direction::V));

	const double fw = (size.width() > 20) ? (size.width() - 20.0) / w : 0.0;
	const double fh = (size.height() > 10) ? (size.height() - 10.0) / h : 0.0;

	// 窗口被拖到极小（或纸张极大）时 zoom 会 <= 0 或爆掉，兜成 1
	double zoom = std::min(fw, fh);
	if (!(zoom > 0.0) || zoom > 100.0)
		zoom = 1.0;

	// 场景坐标 = 设计像素（mm × 屏幕dpi/25.4），与 zoom 无关；zoom 只作用在视图层。
	// 原来把 zoom 烙进场景尺寸（进而烙进每个元素的几何），窗口一 resize，
	// 所有元素的物理尺寸都跟着变；模板里存的坐标也随之漂移。
	_printPrivate->_scene->setSceneRect(0, 0, w, h);
	// 向上取整：场景按 w*zoom（小数）缩放，若这里四舍五入变矮了，
	// 可视区就比内容小零点几像素，AsNeeded 会误弹滚动条
	ui.graphicsView->setFixedSize(qMax(1, static_cast<int>(std::ceil(w * zoom))),
	                              qMax(1, static_cast<int>(std::ceil(h * zoom))));
	ui.graphicsView->resetTransform();
	ui.graphicsView->scale(zoom, zoom);

	// 外围全景视图与编辑视图共用同一个场景，必须套用同一套变换和居中对齐。
	// 它压在背景层，若保持 1:1，就会把同一批元素按另一种比例再画一遍，
	// 在纸张四周的空白区里看到"元素浮在背景上、比例还对不上"。
	QGraphicsView* fullView = _printPrivate->_fullView;
	if (nullptr != fullView)
	{
		fullView->setAlignment(Qt::AlignCenter);
		fullView->resetTransform();
		fullView->scale(zoom, zoom);
	}
}

void Printer::on_lineEdit_left_txtChanged(const QString& txt)
{
	if (!ui.lineEdit_left->hasFocus())
		return;
	_printPrivate->setLeftPos(ui.lineEdit_left->text().toDouble());
}

void Printer::on_lineEdit_top_txtChanged(const QString& txt)
{
	if (!ui.lineEdit_top->hasFocus())
		return;
	_printPrivate->setTopPos(ui.lineEdit_top->text().toDouble());
}

void Printer::on_lineEdit_width_txtChanged(const QString& txt)
{
	if (!ui.lineEdit_width->hasFocus())
		return;
	_printPrivate->setWidth(ui.lineEdit_width->text().toDouble());
}

void Printer::on_lineEdit_height_txtChanged(const QString& txt)
{
	if (!ui.lineEdit_height->hasFocus())
		return;
	_printPrivate->setHeight(ui.lineEdit_height->text().toDouble());
}

void Printer::on_btn_pwd_clicked()
{
	if (_printPrivate->_authority != Authority::NUL)
	{
		_printPrivate->_authority = Authority::NUL;
	}
	else
	{
		PwdDlg dlg(this);
		if (QDialog::Accepted == dlg.exec())
		{
			_printPrivate->_authority = dlg.authority;
		}
	}

	ui.btn_pwd->setIcon(_printPrivate->_authority == Authority::NUL ? QIcon(":/src/res/img/on.png")
	                                                                : QIcon(":/src/res/img/off.png"));

	_updateAuthority();

	_updateUserStatus();
}

void Printer::_updateAuthority()
{
	bool bEnable =
	    _printPrivate->_authority == Authority::Intermediate || _printPrivate->_authority == Authority::Senior;

	_updateAuthorityEnableAll(false);

	// 初级打开、打印
	if (_printPrivate->_authority == Authority::Primary)
	{
		_updateAuthorityPrimary();
	}
	else if (_printPrivate->_authority == Authority::Intermediate) // 中级可以调整位置不能修改内容
	{
		_updateAuthorityIntermediate();
	}
	else if (_printPrivate->_authority == Authority::Senior)
	{
		_updateAuthorityEnableAll(true);
	}

	ui.btn_pwd->setEnabled(true);
}

void Printer::_updateAuthorityEnableAll(bool bEnable)
{
	for (const auto& act : ui.mainToolBar->actions())
	{
		act->setEnabled(bEnable);
	}

	for (const auto& act : ui.menuBar->actions())
	{
		act->setEnabled(bEnable);
	}

	for (const auto& child : ui.widget_set->children())
	{
		QWidget* w = qobject_cast<QWidget*>(child);
		if (nullptr != w)
		{
			w->setEnabled(bEnable);
		}
	}

	for (auto& item : _printPrivate->_scene->items())
	{
		item->setEnabled(bEnable);
	}
}

void Printer::_updateAuthorityPrimary()
{
	ui.menuBar->actions()[0]->setEnabled(true);
	ui.menuBar->actions()[1]->setEnabled(true);
	ui.menuBar->actions()[2]->setEnabled(true);

	ui.action_open->setEnabled(true);
	ui.action_print->setEnabled(true);
	ui.action_print_remote->setEnabled(true);
	ui.action_print_log->setEnabled(true);
}

void Printer::_updateAuthorityIntermediate()
{
	_updateAuthorityEnableAll(true);
}

void Printer::_printViewMousePressEvent(const QPointF& scenePos)
{
	if (_printPrivate->_state == ItemCate::NUL)
	{
		if (_printPrivate->_scene->selectedItems().isEmpty())
		{
			_printPrivate->_selectedRect->setRect(QRectF(scenePos, scenePos));
		}
	}
	ui.graphicsView->update();
}

void Printer::_printViewMouseMoveEvent(const QPointF& scenePos)
{
	_updatePosStatus(scenePos);
	if (_printPrivate->_state != ItemCate::NUL)
	{
		if (_printPrivate->_currentPrintItem != nullptr)
		{
			QRectF rect = _printPrivate->_currentPrintItem->rect();
			rect.setBottomRight(scenePos);
			_printPrivate->_currentPrintItem->setRect(rect);
		}
	}
	else if (_printPrivate->_selectedRect->rect().left() != -1)
	{
		if (!_printPrivate->_scene->items().contains(_printPrivate->_selectedRect))
		{
			_printPrivate->_scene->addItem(_printPrivate->_selectedRect);
		}
		// 正选 反选
		QRectF rect = _printPrivate->_selectedRect->rect();
		if (scenePos.x() > rect.left() && scenePos.y() > rect.top())
		{
			rect.setBottomRight(scenePos);
		}
		else
		{
			rect.setTopLeft(scenePos);
		}
		_printPrivate->_selectedRect->setRect(rect);
	}
}

void Printer::_printViewMouseReleaseEvent()
{
	if (_printPrivate->_state != ItemCate::NUL)
	{
		PrintItem* printItem = _printPrivate->_currentPrintItem;
		if (printItem)
		{
			_printPrivate->_currentPrintItem = nullptr;
			_printPrivate->_state = ItemCate::NUL;

			QString content = PrintItemRegistry::initContent(printItem->itemCate(), this);
			if (content.isEmpty())
			{
				// 取消插入：该元素还没进撤销栈，没有任何命令持有它，直接销毁即可
				_printPrivate->_scene->removeItem(printItem);
				delete printItem;
				ui.graphicsView->update();
				return;
			}

			printItem->setContent(content);
			printItem->update();
			// 画完了才能被拖动：Drawing 期间鼠标事件属于"画框"，这里转成可交互状态
			printItem->setItemStatus(ItemStatus::NUL);
			_printPrivate->commitAddItem(printItem);
		}
	}
	else
	{
		for (const auto& item : _printPrivate->selectedItems())
		{
			if (item != _printPrivate->_selectedRect)
			{
				item->setSelected(true);
			}
		}
		if (_printPrivate->_scene->items().contains(_printPrivate->_selectedRect))
		{
			_printPrivate->_scene->removeItem(_printPrivate->_selectedRect);
		}
		_printPrivate->_selectedRect->setRect(QRect(-1, -1, -1, -1));
	}

	//_printPrivate->_scene->update();
	ui.graphicsView->update();

	auto lst = _printPrivate->_scene->selectedItems();
	if (lst.isEmpty())
	{
		_updateSelected(nullptr);
	}
	else
	{
		_updateSelected(dynamic_cast<PrintItem*>(lst.at(0)));
	}
}

void Printer::_printViewCopy()
{
	_printPrivate->_copyItems.clear();
	auto lst = _printPrivate->_scene->selectedItems();
	for (const auto& item : lst)
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem)
			continue;

		_printPrivate->_copyItems.push_back(*printItem->getPrintItemData());
	}
}

void Printer::_printViewPaste()
{
	_printPrivate->_scene->setSelectionArea(QPainterPath());
	for (auto& item : _printPrivate->_copyItems)
	{
		PrintItem* printItem = _printPrivate->addPrintItem(item.itemCate);
		if (nullptr == printItem)
			continue; // 未知元素类型，跳过

		PrintItemData itemCopy = item; // 复制一份，避免修改原始数据
		QRectF rect = itemCopy.boundingRect;
		rect.moveCenter(rect.center() + QPoint(20, 20));
		itemCopy.boundingRect = rect;
		itemCopy.id = printItem->getId();
		printItem->setPrintItemData(&itemCopy);
		printItem->setSelected(true);
	}
	_printPrivate->_isModify = true;
	_printPrivate->_scene->update();
}

void Printer::_printViewSelectAll()
{
	for (auto& item : _printPrivate->_scene->items())
	{
		item->setSelected(true);
	}
}

void Printer::_printViewEsc()
{
	for (auto& item : _printPrivate->_scene->items())
	{
		item->setSelected(false);
	}
	ui.graphicsView->update();
}

void Printer::_printViewDelete()
{
	// 拖拽途中删除：丢掉拖动快照，避免松手时把已析构的元素塞进撤销栈
	_dragActive = false;
	_dragItems.clear();

	for (const auto item : _printPrivate->_scene->selectedItems())
	{
		// 场景里可能混入橡皮筋等非打印元素，跳过，别把空指针塞进撤销栈
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem)
			continue;

		RemoveCommand* cmd = new RemoveCommand(_printPrivate->_scene, printItem);
		_printPrivate->_undoStack->push(cmd);
		_printPrivate->_isModify = true;
	}
}

void Printer::_printViewKeyLeft()
{
	_moveSelection(-1, 0);
}

void Printer::_printViewKeyUp()
{
	_moveSelection(0, -1);
}

void Printer::_printViewKeyRight()
{
	_moveSelection(1, 0);
}

void Printer::_printViewKeyDown()
{
	_moveSelection(0, 1);
}

void Printer::_itemDbClick(PrintItem* item)
{
	if (_printPrivate->_authority != Authority::Senior)
	{
		QMessageBox::critical(this, "Error", "无编辑权限！");
		return;
	}

	if (PrintItemRegistry::edit(item->itemCate(), item, _printPrivate.get(), this))
		_printPrivate->_isModify = true;
}

void Printer::_itemClick(PrintItem* item)
{
	_updateSelected(item);
}

void Printer::_itemMove(PrintItem* item)
{
	_updateSelected(item);
}

void Printer::_itemDrag(PrintItem* item, qreal dx, qreal dy)
{
	if (nullptr == _printPrivate || nullptr == _printPrivate->_scene)
		return;

	if (!_dragActive)
	{
		_dragActive = true;
		_dragItems.clear();

		for (const auto& obj : _printPrivate->_scene->selectedItems())
		{
			auto* printItem = dynamic_cast<PrintItem*>(obj);
			if (nullptr == printItem)
				continue; // 选框等非打印元素

			_dragItems.push_back({printItem, printItem->rect(), printItem->rect()});
		}

		// 兜底：正常按下时 QGraphicsItem 已经把当前项选上，这里再保险一次
		if (_dragItems.isEmpty() && nullptr != item)
		{
			_dragItems.push_back({item, item->rect(), item->rect()});
		}
	}

	for (auto& entry : _dragItems)
	{
		QRectF rect = entry.newRect;
		rect.moveTo(rect.topLeft() + QPointF(dx, dy));
		entry.newRect = rect;
		entry.item->setRect(rect);
	}

	ui.graphicsView->update();
}

void Printer::_itemDragFinished(PrintItem* item)
{
	Q_UNUSED(item);

	if (!_dragActive)
		return;
	_dragActive = false;

	QVector<RectCommandItem_t> changedItems;
	changedItems.reserve(_dragItems.size());
	for (const auto& entry : _dragItems)
	{
		if (entry.oldRect != entry.newRect)
			changedItems.push_back(entry);
	}
	_dragItems.clear();

	if (changedItems.isEmpty())
		return;

	_printPrivate->_undoStack->push(new RectCommand(_printPrivate->_scene, changedItems));
	_printPrivate->_isModify = true;
	ui.graphicsView->update();
}

void Printer::_moveSelection(qreal xoffset, qreal yoffset)
{
	QRectF oldRect;
	QRectF newRect;

	QVector<RectCommandItem_t> cmdItems;

	for (const auto& item : _printPrivate->_scene->selectedItems())
	{
		auto* printItem = dynamic_cast<PrintItem*>(item);
		if (nullptr == printItem)
			continue;

		oldRect = newRect = printItem->rect();

		newRect.moveTo(newRect.topLeft() + QPointF(xoffset, yoffset));

		cmdItems.push_back({printItem, oldRect, newRect});
	}

	if (!cmdItems.isEmpty())
	{
		RectCommand* cmd = new RectCommand(_printPrivate->_scene, cmdItems);
		_printPrivate->_undoStack->push(cmd);
		_printPrivate->_isModify = true;
	}
	ui.graphicsView->update();
}

void Printer::_itemAdd(const PrintItem* item)
{
	auto* printItem = const_cast<PrintItem*>(item);
	if (nullptr == printItem)
		return;

	connect(printItem, &PrintItem::printItemDbClickSignal, this, &Printer::_itemDbClick);
	connect(printItem, &PrintItem::printItemClickSignal, this, &Printer::_itemClick);
	connect(printItem, &PrintItem::printItemMoveSignal, this, &Printer::_itemMove);
	connect(printItem, &PrintItem::printItemDragSignal, this, &Printer::_itemDrag);
	connect(printItem, &PrintItem::printItemDragFinishedSignal, this, &Printer::_itemDragFinished);
}
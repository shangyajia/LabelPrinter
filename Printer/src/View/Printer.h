#pragma once

#include <QtWidgets/QMainWindow>
#include <memory>

#include "ui_Printer.h"
#include "PrintItem.h"
#include "undo/RectCommand.h"

class PrinterPrivate;
class PrintItem;

/**
 * @brief 主窗口 — View/Controller 层
 *
 * 负责 UI 交互和用户操作委托，业务逻辑下沉到 PrinterPrivate。
 * 架构：Printer(View) → PrinterPrivate(Model) → PrintItemRegistry(Factory)
 */
class Printer : public QMainWindow
{
	Q_OBJECT

public:
	Printer(QWidget* parent = nullptr);
	~Printer();

private slots:
	void on_action_new_triggered();
	void on_action_open_triggered();
	void on_action_save_triggered();
	void on_action_line_label_triggered();

	void on_action_print_emptyPage_triggered(bool triggered);
	void on_action_print_sample_triggered(bool triggered);
	void on_action_print_content_triggered(bool triggered);

	void on_action_print_triggered();
	void on_action_print_remote_triggered();
	void on_action_repaint_triggered();
	void on_action_print_log_triggered();

	void on_action_barcode_triggered();
	void on_action_qr_triggered();
	void on_action_text_triggered();
	void on_action_img_triggered();
	void on_action_line_triggered();
	void on_action_circle_triggered();
	void on_action_rect_triggered();

	void on_action_undo_triggered();
	void on_action_redo_triggered();
	void on_action_rotate_triggered();

	void on_action_leftAlign_triggered();
	void on_action_hCenter_triggered();
	void on_action_rightAlign_triggered();
	void on_action_topAlign_triggered();
	void on_action_vCenter_triggered();
	void on_action_bottomAlign_triggered();
	void on_action_HDistribute_triggered();
	void on_action_VDistribute_triggered();

	void on_action_version_triggered();
	void on_action_key_map_triggered();

	void on_btn_paperSize_clicked();

	void on_lineEdit_left_txtChanged(const QString& txt);
	void on_lineEdit_top_txtChanged(const QString& txt);
	void on_lineEdit_width_txtChanged(const QString& txt);
	void on_lineEdit_height_txtChanged(const QString& txt);

	void on_btn_pwd_clicked();

	void _printViewMousePressEvent(const QPointF& scenePos);
	void _printViewMouseMoveEvent(const QPointF& scenePos);
	void _printViewMouseReleaseEvent();

	void _printViewCopy();
	void _printViewPaste();
	void _printViewSelectAll();
	void _printViewEsc();
	void _printViewDelete();

	void _printViewKeyLeft();
	void _printViewKeyUp();
	void _printViewKeyRight();
	void _printViewKeyDown();

	void _itemDbClick(PrintItem* item);
	void _itemClick(PrintItem* item);
	void _itemMove(PrintItem* item);

	/// @brief 拖拽中：把选中项整体平移 (dx, dy)，起手时快照原矩形
	void _itemDrag(PrintItem* item, qreal dx, qreal dy);

	/// @brief 拖拽结束：把整段拖动合并成一条 RectCommand 入撤销栈
	void _itemDragFinished(PrintItem* item);

	/// @brief 把当前选中的元素整体平移 (xoffset, yoffset)（方向键微调用）
	void _moveSelection(qreal xoffset, qreal yoffset);

	void _itemAdd(const PrintItem* item);

protected:
	void closeEvent(QCloseEvent* e) override;
	void resizeEvent(QResizeEvent* event) override;

private:
	void _init();
	void _initDataSourceMenu();
	void _initStyle();
	void _initSetToolBar();
	void _initUIState();
	void _initConnections();
	void _initStatusBar();
	void _loadPrintItem();
	void _updatePosStatus(const QPointF& scenePos);
	void _updateUserStatus();
	void _updateFileInfo();
	void _updateSelected(PrintItem* item);
	void _updateAuthority();
	void _updateAuthorityEnableAll(bool bEnable);
	void _updateAuthorityPrimary();
	void _updateAuthorityIntermediate();


	void _zoomPaper();
	bool _open(const QString& custID, const QString& pol, const QString& pkgType);
	void _setPaperSize(double width, double height);


private:
	std::unique_ptr<PrinterPrivate> _printPrivate;
	QLabel* _userStatus;
	QLabel* _posStatus;
	QLabel* _printerStatus;
	QLabel* _fileInfo;

	friend class MyPrintView;
	friend class PaperCommand;

	/// 拖拽状态：起手时快照所有选中项的原矩形，松手时一次性提交撤销
	bool _dragActive = false;
	QVector<RectCommandItem_t> _dragItems;

private:
	Ui::PrinterClass ui;
};

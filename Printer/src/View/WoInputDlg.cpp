#include "WoInputDlg.h"
#include <QMessageBox>
#include <QCalendarWidget>
#include "AppData/AppData.h"

#pragma execution_character_set("utf-8")

WoInputDlg::WoInputDlg(const QString& woID, const QString& pkgType, QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	ui.comboBox_pkgType->addItems(AppData::instance().pkgTypeMapper.keys());

	ui.lineEdit_wo->setText(woID);
	ui.comboBox_pkgType->setCurrentText(pkgType);	
	// QDateEdit 不能真正为空（QDateTimeEdit 始终持有有效日期，setDate(QDate()) 会被忽略）。
	// 用 minimumDate 当"未填写"哨兵，配合 specialValueText 让它显示为空白
	ui.dateEdit_prod->setMinimumDate(QDate(2000, 1, 1));
	ui.dateEdit_prod->setSpecialValueText(" ");
	ui.dateEdit_prod->setDate(ui.dateEdit_prod->minimumDate());

	// 字段保持空白，但日历弹窗从当月开始显示。QDateTimeEdit 弹出前会把日历的选中日期
	// 同步成编辑框当前值（哨兵 2000-01-01），所以在弹窗 Show 之后用事件过滤器纠正。
	// 注意不能在这里 setSelectedDate：该信号会被 QDateTimeEdit 写回编辑框，字段就不再是空的了。
	_prodCalendar = ui.dateEdit_prod->calendarWidget();
	_prodCalendar->installEventFilter(this);
}

WoInputDlg::~WoInputDlg()
{
}

bool WoInputDlg::eventFilter(QObject* watched, QEvent* event)
{
	// 只在日期仍为空（停在哨兵值）时翻到当月：用户已选过日期就按他选的显示。
	// 用 setCurrentPage 只改变显示的月份，不触发选中日期信号，编辑框保持空白。
	if (watched == _prodCalendar && event->type() == QEvent::Show
		&& ui.dateEdit_prod->date() == ui.dateEdit_prod->minimumDate())
	{
		const QDate today = QDate::currentDate();
		_prodCalendar->setCurrentPage(today.year(), today.month());
	}

	return QDialog::eventFilter(watched, event);
}

void WoInputDlg::on_btn_ok_clicked()
{
	const QString wo = ui.lineEdit_wo->text().trimmed();
	if (wo.isEmpty())
	{
		QMessageBox::warning(this, "提示", "工单号不能为空");
		ui.lineEdit_wo->setFocus();
		return;
	}	

	// 停在哨兵值上就是没填，传空字符串给后端，不要传 2000-01-01
	prodDate = (ui.dateEdit_prod->date() == ui.dateEdit_prod->minimumDate())
		? QString()
		: ui.dateEdit_prod->date().toString("yyyy-MM-dd");

	if (prodDate.isEmpty())
	{
		QMessageBox::warning(this, "提示", "生产日期不能为空");
		return;
	}

	// toInt() 不校验：空串/负数/超范围都会静默变成 0 或垃圾值，直接进打印流程就是打 0 张
	bool ok = false;
	const int qty = ui.lineEdit_qty->text().trimmed().toInt(&ok);
	if (!ok || qty <= 0 || qty > 100000)
	{
		QMessageBox::warning(this, "提示", "打印数量必须是 1 ~ 100000 之间的整数");
		ui.lineEdit_qty->setFocus();
		return;
	}



	woId = wo;
	pkgTypeZH = ui.comboBox_pkgType->currentText();
	batchQty = qty;
	inputPn = ui.lineEdit_inputPn->text().trimmed();

	accept();
}
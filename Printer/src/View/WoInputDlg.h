#pragma once

#include <QDialog>

#include "ui_WoInputDlg.h"

class QCalendarWidget;

class WoInputDlg : public QDialog
{
	Q_OBJECT

public:
	WoInputDlg(const QString& woID, const QString& pkgType, QWidget* parent = nullptr);
	~WoInputDlg();

protected:
	/// @brief 生产日期为空时，把日历弹窗的定位日期纠正为当天
	bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
	void on_btn_ok_clicked();

public:
	QString woId;
	//QString pkgTypeEN;
	QString pkgTypeZH;
	QString prodDate;
	QString inputPn;

	int  batchQty = 0;

private:
	Ui::WoInputDlgClass ui;

	/// @brief 生产日期的日历弹窗，用于在弹出时把它定位到当天
	QCalendarWidget* _prodCalendar = nullptr;
};

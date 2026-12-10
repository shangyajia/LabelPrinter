#pragma once

#include <QDialog>
#include "ui_RectPropertySetDlg.h"
#include "PrintItem.h"

class RectPropertySetDlg : public QDialog
{
	Q_OBJECT

public:
	RectPropertySetDlg(PrintItem* printItem, QWidget* parent = nullptr);
	~RectPropertySetDlg();

private slots:
	void on_btn_ok_clicked();

public:
	PrintItemData _printItemData;

private:
	Ui::RectPropertySetDlgClass ui;
};

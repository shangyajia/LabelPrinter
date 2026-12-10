#pragma once

#include <QDialog>
#include <QMap>

#include "ui_FileDlg.h"

#include "Struct/LabelFmt.h"

class FileDlg : public QDialog
{
	Q_OBJECT

public:
	FileDlg(bool isSave, QWidget* parent = nullptr);
	~FileDlg();

private slots:
	void on_btn_ok_clicked();
	void on_btn_cancel_clicked();

public:
	QString customer;
	QString pol;
	QString labelType;

private:
	QMap<QString, std::vector<LabelCustomerPOL>> _customerPolMap;

private:
	Ui::FileDlgClass ui;
};

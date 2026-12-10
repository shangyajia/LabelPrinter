#pragma once

#include <QDialog>
#include "ui_PrintLogDlg.h"

#include "Model/PrintLogModel.h"

class PrintLogDlg : public QDialog
{
	Q_OBJECT

public:
	PrintLogDlg(QWidget* parent = nullptr);
	~PrintLogDlg();

private:
	void _init();
	void _initStyle();

private slots:
	void on_btn_query_clicked();
	void on_btn_print_clicked();

private:
	PrintLogModel* _model;

private:
	Ui::PrintLogDlgClass ui;
};

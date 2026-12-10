#pragma once

#include <QDialog>
#include "ui_PaperSizeDlg.h"

class PaperSizeDlg : public QDialog
{
	Q_OBJECT

public:
	PaperSizeDlg(double width, double height, QWidget* parent = nullptr);
	~PaperSizeDlg();

private slots:
	void on_btn_ok_clicked();

public:
	double width = 0.0;
	double height = 0.0;

private:
	Ui::PaperSizeDlgClass ui;
};

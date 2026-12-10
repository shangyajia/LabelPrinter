#pragma once

#include <QDialog>
#include "ui_LineLabelDlg.h"

class QComboBox;

class LineLabelDlg : public QDialog
{
	Q_OBJECT

public:
	LineLabelDlg(QWidget* parent = nullptr);
	~LineLabelDlg();

private slots:
	void btn_save_clicked();

private:
	void _init();

private:
	QComboBox* _cmb;
	int _editRow = -1;

private:
	Ui::LineLabelDlgClass ui;
};

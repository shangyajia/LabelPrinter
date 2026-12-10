#pragma once

#include <QDialog>
#include "ui_ComDlg.h"

struct Property_t
{
	QString label;
	QString val;
};

class QLineEdit;

class ComDlg : public QDialog
{
	Q_OBJECT

public:
	ComDlg(std::vector<Property_t*> props, QWidget *parent = nullptr);
	~ComDlg();

private slots:
	void on_btn_ok_clicked();
	
private:
	std::vector<Property_t*> _prpos;
	std::vector<QLineEdit*> _lineEdits;

private:
	Ui::ComDlgClass ui;
};


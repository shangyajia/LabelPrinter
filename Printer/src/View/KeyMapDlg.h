#pragma once

#include <QDialog>
#include "ui_KeyMapDlg.h"

class KeyMapDlg : public QDialog
{
	Q_OBJECT

public:
	KeyMapDlg(QWidget *parent = nullptr);
	~KeyMapDlg();

private:
	void initStyle();
	void initTable();

private:
	QVector<QStringList> keyMaps;

private:
	Ui::KeyMapDlgClass ui;
};

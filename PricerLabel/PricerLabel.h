#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_PricerLabel.h"

class PricerLabel : public QMainWindow
{
	Q_OBJECT

public:
	PricerLabel(QWidget* parent = nullptr);
	~PricerLabel();

private slots:
	void on_btn_ok_clicked();

private:
	QString getCheckSN(const QString& sn);
	QString strAutoIncrement(const QString& sn);
	void save2DB(const QString& rxRaw, const QString& pkgType);

private:
	Ui::PricerLabelClass ui;
};

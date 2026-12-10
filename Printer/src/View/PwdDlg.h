#pragma once

#include <QDialog>
#include "ui_PwdDlg.h"

#include "Header.hpp"

class PwdDlg : public QDialog
{
	Q_OBJECT

public:
	PwdDlg(QWidget* parent = nullptr);
	~PwdDlg();

private slots:
	void on_btn_ok_clicked();

private:
	void _init();

public:
	Authority authority = Authority::NUL;

private:
	/// @brief 连续失败上限（客户端基础限次，防止手工暴力试密码）
	static constexpr int kMaxFailedCount = 5;

	int _failedCount = 0;

	Ui::PwdDlgClass ui;
};

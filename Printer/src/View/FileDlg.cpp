#include "FileDlg.h"

#include <QMessageBox>

#include "AppData/AppData.h"
#include "Service/LabelService.h"

#pragma execution_character_set("utf-8")

FileDlg::FileDlg(bool isSave, QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	ui.comboBox_customer->setEditable(isSave);
	ui.comboBox_pol->setEditable(isSave);
	setWindowTitle(isSave ? "保存" : "打开");

	connect(ui.comboBox_customer, &QComboBox::currentTextChanged, this, [=](const QString& text) {
		if (isSave) return;

		ui.comboBox_pol->clear();
		
		if (_customerPolMap.contains(text))
		{
			QStringList lst;
			for (const auto& l : _customerPolMap[text])
			{
				QString pol = QString::fromUtf8(l.pol.c_str());
				if (!lst.contains(pol))
				{
					lst << pol;
				}
			}
			ui.comboBox_pol->addItems(lst);
		}
		});

	ui.comboBox_labelType->addItems(AppData::instance().pkgTypeMapper.keys());
	if (isSave)
	{
		ui.comboBox_customer->setEditText(AppData::instance().customerId);
		ui.comboBox_pol->setEditText(AppData::instance().pol);
		ui.comboBox_labelType->setCurrentText(AppData::instance().packageType);
	}
	else
	{
		LabelService srv;
		const auto& ret = srv.getAllCustomerPOL();
		QString customerCode;
		for (const auto& l : ret)
		{
			customerCode = QString::fromUtf8(l.customerCode.c_str());
			if (_customerPolMap.contains(customerCode))
			{
				_customerPolMap[customerCode].push_back(l);
			}
			else
			{
				_customerPolMap[customerCode].push_back(l);
				ui.comboBox_customer->addItem(customerCode);
			}
		}
	}

	if (!AppData::instance().customerId.isEmpty())
	{
		ui.comboBox_customer->setCurrentText(AppData::instance().customerId);
	}
	if (!AppData::instance().pol.isEmpty())
	{
		ui.comboBox_pol->setCurrentText(AppData::instance().pol);
	}
	if (!AppData::instance().packageType.isEmpty())
	{
		ui.comboBox_labelType->setCurrentText(AppData::instance().packageType);
	}
}

FileDlg::~FileDlg()
{
}

void FileDlg::on_btn_ok_clicked()
{
	customer = ui.comboBox_customer->currentText().trimmed();

	if (customer.isEmpty())
	{
		QMessageBox::critical(this, "错误", "客户代码不能为空!");
		return;
	}

	pol = ui.comboBox_pol->currentText().trimmed();
	if (pol.isEmpty())
	{
		QMessageBox::critical(this, "错误", "出货地不能为空!");
		return;
	}

	labelType = ui.comboBox_labelType->currentText();

	return accept();
}

void FileDlg::on_btn_cancel_clicked()
{
	return reject();
}
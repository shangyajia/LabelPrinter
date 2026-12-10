#include "RectPropertySetDlg.h"

RectPropertySetDlg::RectPropertySetDlg(PrintItem* printItem, QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	_printItemData = *printItem->getPrintItemData();

	if (!_printItemData.subStr.isEmpty())
	{
		ui.lineEdit_width->setText(_printItemData.subStr[0].content);
	}

	if (_printItemData.subStr.size() >= 2)
	{
		ui.lineEdit_round->setText(_printItemData.subStr[1].content);
	}
}

RectPropertySetDlg::~RectPropertySetDlg()
{
}

void RectPropertySetDlg::on_btn_ok_clicked()
{
	_printItemData.subStr.clear();

	SubStr lineWidth;
	lineWidth.content = ui.lineEdit_width->text();
	SubStr round;
	round.content = ui.lineEdit_round->text();

	_printItemData.subStr.push_back(lineWidth);
	_printItemData.subStr.push_back(round);

	accept();
}
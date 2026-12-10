#include "PaperSizeDlg.h"

PaperSizeDlg::PaperSizeDlg(double width, double height, QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	ui.lineEdit_width->setText(QString::number(width, 'f', 2));
	ui.lineEdit_height->setText(QString::number(height, 'f', 2));

	connect(ui.lineEdit_width, &QLineEdit::textChanged, this, [&]() {
		ui.label_status->setText("");
		});

	connect(ui.lineEdit_height, &QLineEdit::textChanged, this, [&]() {
		ui.label_status->setText("");
		});
}

PaperSizeDlg::~PaperSizeDlg()
{
}

void PaperSizeDlg::on_btn_ok_clicked()
{
	width = ui.lineEdit_width->text().toDouble();
	height = ui.lineEdit_height->text().toDouble();

	if (width < 0.01 || height < 0.01)
	{
		ui.label_status->setText("宽、高设置有误!");
		return;
	}
	accept();
}
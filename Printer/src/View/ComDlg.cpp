#include "ComDlg.h"
#include <QLabel>
#include <QLineEdit>


ComDlg::ComDlg(std::vector<Property_t*> props,QWidget *parent)
	: QDialog(parent)
	, _prpos(props)
{
	ui.setupUi(this);

	for (const auto& p: props)
	{
		QLabel* label = new QLabel(p->label,this);

		QLineEdit* edit = new QLineEdit(p->val, this);
		_lineEdits.push_back(edit);

		QHBoxLayout* layout = new QHBoxLayout();

		layout->addWidget(label,1);
		layout->addWidget(edit,2);

		ui.vLayout->addLayout(layout);
	}
}

ComDlg::~ComDlg()
{
}


void ComDlg::on_btn_ok_clicked()
{
	for (size_t i = 0,length = _prpos.size(); i < length; i++)
	{
		_prpos[i]->val = _lineEdits[i]->text();
	}

	accept();
}


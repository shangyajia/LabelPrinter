#include "LineLabelDlg.h"
#include <QHeaderView>
#include <QComboBox>
#include "AppData/AppData.h"
#include "AppInit/AppInit.h"
#include "Service/PkgTypeService.h"

LineLabelDlg::LineLabelDlg(QWidget* parent)
	: QDialog(parent)
{
	ui.setupUi(this);

	_init();
}

LineLabelDlg::~LineLabelDlg()
{
}

void LineLabelDlg::_init()
{
	_cmb = new QComboBox(ui.tableWidget);
	_cmb->setObjectName("cmb");
	_cmb->hide();

	PkgTypeService srv;
	const auto& vec = srv.getPkgType();
	for (const auto& p : vec)
	{
		_cmb->addItem(QString(p.pkgTypeZH.c_str()));
	}
	_cmb->addItem("");

	int nRow = 10;
	constexpr int nCol = 3;

	size_t sz = AppData::instance().lineLabels.size();
	if (sz > nRow)
	{
		nRow = sz;
	}

	ui.tableWidget->setRowCount(nRow);
	ui.tableWidget->setColumnCount(nCol);
	ui.tableWidget->verticalHeader()->hide();
	ui.tableWidget->setFocusPolicy(Qt::FocusPolicy::NoFocus);

	ui.tableWidget->setHorizontalHeaderLabels(QStringList() << "线别" << "包装类型" << "料号");
	ui.tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeMode::ResizeToContents);
	ui.tableWidget->horizontalHeader()->setSectionsClickable(false);
	//ui.tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Stretch);
	ui.tableWidget->horizontalHeader()->setStretchLastSection(true);
	ui.tableWidget->setAlternatingRowColors(true);
	ui.tableWidget->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeMode::Stretch);
	ui.tableWidget->setSelectionMode(QAbstractItemView::SelectionMode::NoSelection);

	QTableWidgetItem* item = nullptr;
	for (int r = 0; r < nRow; ++r)
	{
		for (int c = 0; c < nCol; ++c)
		{
			item = new QTableWidgetItem();
			if (1 == c)
			{
				item->setFlags(item->flags() & (~Qt::ItemIsEditable));
			}
			ui.tableWidget->setItem(r, c, item);
		}
	}

	for (size_t i = 0; i < sz; i++)
	{
		ui.tableWidget->item(i, 0)->setText(QString::fromUtf8(AppData::instance().lineLabels[i].lineId.c_str()));
		ui.tableWidget->item(i, 1)->setText(QString::fromUtf8(AppData::instance().lineLabels[i].pkgType.c_str()));
		ui.tableWidget->item(i, 2)->setText(QString::fromUtf8(AppData::instance().lineLabels[i].pn.c_str()));
	}

	connect(ui.tableWidget, &QTableWidget::doubleClicked, this, [&](const QModelIndex& index) {
		int col = index.column();
		int row = index.row();
		if (1 != col) return;

		_cmb->setCurrentText(index.data().toString());

		auto rect = ui.tableWidget->visualRect(index);
		_cmb->resize(rect.width() + 1, rect.height() + 1);
		_cmb->move(rect.topLeft() + QPoint(0, ui.tableWidget->horizontalHeader()->height()));
		_cmb->show();

		_editRow = row;
		});

	connect(_cmb, &QComboBox::currentTextChanged, this, [&](const QString& txt) {
		if (_editRow == -1) return;
		ui.tableWidget->item(_editRow, 1)->setText(txt);
		_editRow = -1;
		_cmb->hide();
		});

	connect(ui.tableWidget, &QTableView::pressed, this, [&](const QModelIndex& index) {
		_cmb->hide();
		_editRow = -1;
		});

	connect(ui.btn_save, &QPushButton::clicked, this, &LineLabelDlg::btn_save_clicked);
}

void LineLabelDlg::btn_save_clicked()
{
	AppData::instance().lineLabels.clear();

	int Row = ui.tableWidget->rowCount();
	QString lineId, pkgType, pn;

	for (int r = 0; r < Row; r++)
	{
		lineId = ui.tableWidget->item(r, 0)->text();
		pkgType = ui.tableWidget->item(r, 1)->text();
		pn = ui.tableWidget->item(r, 2)->text();
		if (lineId.isEmpty() || pkgType.isEmpty() || pn.isEmpty()) continue;

		AppData::instance().lineLabels.push_back({ std::string(lineId.toUtf8()),std::string(pn.toUtf8()),std::string(pkgType.toUtf8()) });
	}

	AppInit init;
	init.saveLineLabels();
}
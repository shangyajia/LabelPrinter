#include "PrintLogDlg.h"

#include <QMessageBox>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMenu>
#include <QClipboard>
#include <QFile>

#include "AppData/AppData.h"
#include "Config/Config.h"
#include "AppEvent/AppEvent.hpp"
#include "Service/LabelPrintRecordService.h"

#pragma execution_character_set("utf-8")

PrintLogDlg::PrintLogDlg(QWidget* parent) : QDialog(parent)
{
	ui.setupUi(this);

	_initStyle();
	_init();
}

PrintLogDlg::~PrintLogDlg() {}

void PrintLogDlg::_initStyle()
{
	QFile file(":/src/res/style/printLogStyle.qss");
	if (file.open(QFile::ReadOnly))
	{
		QTextStream stream(&file);
		stream.setCodec("UTF-8");
		QString style = stream.readAll();
		file.close();
		this->setStyleSheet(style);
	}
}

void PrintLogDlg::_init()
{
	_model = new PrintLogModel(this);
	ui.tableView->setModel(_model);

	ui.tableView->setFocusPolicy(Qt::NoFocus);
	ui.tableView->verticalHeader()->hide();
	ui.tableView->setSelectionMode(QAbstractItemView::SingleSelection);
	ui.tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
	ui.tableView->horizontalHeader()->setHighlightSections(false);

	ui.tableView->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(ui.tableView, &QTableView::customContextMenuRequested, this, [&](const QPoint& pos) {
		// 通过位置找到鼠标下的单元格
		QModelIndex index = ui.tableView->indexAt(pos);
		if (!index.isValid())
			return; // 点在空白区域，不弹菜单

		QMenu menu(this);
		QAction* copyAction = menu.addAction("复制");

		// 点击后复制该单元格
		connect(copyAction, &QAction::triggered, this, [this, index]() {
			QString text = index.data(Qt::DisplayRole).toString();
			QApplication::clipboard()->setText(text);
		});

		// 在鼠标位置弹出菜单（注意用 viewport 转换坐标）
		menu.exec(ui.tableView->viewport()->mapToGlobal(pos));
	});
}

void PrintLogDlg::on_btn_query_clicked()
{
	QString woId = ui.lineEdit_wo->text();
	if (woId.isEmpty())
	{
		QMessageBox::critical(this, "Error", "请输入工单号!");
		return;
	}

	LabelPrintRecordService srv;

	const auto& vec = srv.getPrintRecord(woId);

	QJsonArray jsonArr;
	for (size_t i = 0, length = vec.size(); i < length; i++)
	{
		QString rxRaw = vec[i].label;
		QJsonDocument doc = QJsonDocument::fromJson(rxRaw.toUtf8());
		QJsonObject obj = doc.object();
		obj["Id"] = QString::number(vec[i].id);
		obj["TrxGuid"] = vec[i].trxGuid;
		jsonArr.append(obj);
	}

	if (jsonArr.isEmpty())
	{
		QMessageBox::information(this, "提示", "没有查询到记录！");
		return;
	}

	QJsonObject obj = jsonArr.at(0).toObject();
	_model->setHeaderList(obj.keys());
	_model->setData(jsonArr);
	_model->update();

	ui.tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
}

void PrintLogDlg::on_btn_print_clicked()
{
	QModelIndex currentIndex = ui.tableView->currentIndex();
	if (!currentIndex.isValid())
	{
		QMessageBox::critical(this, "Error", "请选中要打印的行");
		return;
	}
	int row = currentIndex.row();

	QString id = _model->getId(row);
	LabelPrintRecordService srv;
	const LabelPrintRecord record = srv.getPrintRecordId(id.toInt());

	QString custID = record.customerCode;
	QString pol = record.pol;
	QString pkgType = record.labelType;

	// 英文包型 -> 中文包型：反查一次即可
	const QString pkgTypeZH = AppData::instance().pkgTypeMapper.key(pkgType);

	if (AppData::instance().customerId.isEmpty())
	{
		emit AppEvent::instance() -> openFile(custID, pol, pkgTypeZH);
	}
	else
	{
		// value()：operator[] 在键不存在时会往全局映射表里插一个空项
		const QString pkgTypeEN = AppData::instance().pkgTypeMapper.value(AppData::instance().packageType);

		if (AppData::instance().customerId != custID || AppData::instance().pol != pol || pkgTypeEN != pkgType)
		{
			if (QMessageBox::Yes !=
			    QMessageBox::question(this, "提示",
			                          QString("即将打开 %1 %2 %3,是否执行?").arg(custID).arg(pol).arg(pkgTypeZH)))
				return;

			emit AppEvent::instance() -> openFile(custID, pol, pkgTypeZH);
		}
	}

	// QString trxGuid = _model->getTrxGuid(row);
	emit AppEvent::instance() -> printSignal(id.toInt());
}
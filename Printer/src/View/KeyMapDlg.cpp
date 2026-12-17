#include "KeyMapDlg.h"

#include <QFile>
#include <QTextStream>
#include <QHeaderView>

#pragma execution_character_set("utf-8")

KeyMapDlg::KeyMapDlg(QWidget* parent) : QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	initStyle();
	initTable();
}

KeyMapDlg::~KeyMapDlg() {}

void KeyMapDlg::initStyle()
{
	QFile file(":/src/res/style/aboutStyle.qss");
	if (file.open(QFile::ReadOnly))
	{
		QTextStream stream(&file);
		stream.setCodec("UTF-8");
		QString style = stream.readAll();
		file.close();
		this->setStyleSheet(style);
	}
}

void KeyMapDlg::initTable()
{

	keyMaps = {
	    QStringList() << "ctrl+A" << "全选",         QStringList() << "ctrl+C" << "复制",
	    QStringList() << "ctrl+V" << "粘贴",         QStringList() << "ctrl+Z" << "撤消",
	    QStringList() << "ctrl+Y" << "恢复",         QStringList() << "ctrl+S" << "保存",
	    QStringList() << "ctrl+单选" << "选中/取消", QStringList() << "Del" << "删除",
	    QStringList() << "Esc" << "取消选择",        QStringList() << "方向键" << "移动",

	};

	QStringList header{"序号", "快捷键", "说明"};
	int nRow = keyMaps.size();
	int nCol = header.size();
	ui.tableWidget->setRowCount(nRow);
	ui.tableWidget->setColumnCount(nCol);
	ui.tableWidget->verticalHeader()->hide();
	ui.tableWidget->setFocusPolicy(Qt::FocusPolicy::NoFocus);
	ui.tableWidget->setHorizontalHeaderLabels(header);
	ui.tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeMode::ResizeToContents);
	ui.tableWidget->horizontalHeader()->setSectionsClickable(false);
	ui.tableWidget->horizontalHeader()->setStretchLastSection(true);
	ui.tableWidget->setAlternatingRowColors(true);
	ui.tableWidget->setSelectionMode(QAbstractItemView::SelectionMode::NoSelection);

	ui.tableWidget->verticalHeader()->setFixedWidth(30);
	ui.tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);

	for (int i = 0, length = keyMaps.size(); i < length; i++)
	{
		ui.tableWidget->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
		ui.tableWidget->setItem(i, 1, new QTableWidgetItem(keyMaps[i][0]));
		ui.tableWidget->setItem(i, 2, new QTableWidgetItem(keyMaps[i][1]));
	}
}
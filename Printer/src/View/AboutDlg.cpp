#include "AboutDlg.h"
#include <QHeaderView>
#include <QFile>
#include <QTextStream>

#include "AppData/AppData.h"

#pragma execution_character_set("utf-8")

AboutDlg::AboutDlg(QWidget* parent) : QDialog(parent)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	initStyle();
	initTable();
}

AboutDlg::~AboutDlg() {}

void AboutDlg::initStyle()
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

void AboutDlg::initTable()
{
	ui.label_currVer->setText("当前版本: " + AppData::instance().AppVer);

	vers = {
	    QStringList() << "1.2.0" << "2026-08-13" << "正式版发布",
	    QStringList() << "1.2.1" << "2026-08-13" << "增加权限管理",
	    QStringList() << "1.2.2" << "2026-08-25" << "增加打印留样",
	    QStringList() << "1.2.3" << "2026-09-02" << "中文乱码修改",
	    QStringList() << "1.2.4" << "2026-09-18" << "增加保存打印内容",
	    QStringList() << "1.2.5" << "2026-11-04" << "增加设置打印数量",
	    QStringList() << "1.2.6" << "2026-11-09" << "条码按顺序批量补打",
	    QStringList() << "1.2.7" << "2026-11-09" << "条码内容无法连续删除",
	    QStringList() << "1.2.8" << "2026-11-09" << "增加设置生产日期",
	    QStringList() << "1.2.9" << "2026-11-09" << "修改二维码内容刷新错误",
	    QStringList() << "1.3.0" << "2026-11-10" << "修改条码,二维码尺寸吸附",
	    QStringList() << "1.3.1" << "2026-11-10" << "修改条码,二维码不好扫的问题",
	    QStringList() << "1.3.2" << "2026-11-11" << "修改二维码数据太长不显示",
	    QStringList() << "1.3.3" << "2026-11-17" << "修改屏幕与打印机坐标比例",
	    QStringList() << "1.3.4" << "2026-11-17" << "修改93码无法编辑、生产日期校验",
	    QStringList() << "1.3.8" << "2026-11-23" << "卡控工单客户代码与模板是否一致",
	    QStringList() << "1.3.9" << "2026-12-07" << "上传UserID到服务端",
	    QStringList() << "1.4.0" << "2026-12-16" << "增加自定义打印料号",
	    QStringList() << "1.4.1" << "2026-12-16" << "取消自定义打印料号",
	    QStringList() << "1.4.2" << "2026-12-17" << "修改数据请求改为HTTP",

	};

	QStringList header{"序号", "版本", "日期", "发布说明"};
	int nRow = vers.size();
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

	for (int i = 0, length = vers.size(); i < length; i++)
	{
		ui.tableWidget->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
		ui.tableWidget->setItem(i, 1, new QTableWidgetItem(vers[i][0]));
		ui.tableWidget->setItem(i, 2, new QTableWidgetItem(vers[i][1]));
		ui.tableWidget->setItem(i, 3, new QTableWidgetItem(vers[i][2]));
	}
}
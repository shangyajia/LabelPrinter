#include "PropertySetDlg.h"

#include <QFontDialog>
#include <QCheckBox>
#include <QGroupBox>
#include <QHash>
#include <QLabel>
#include <QSignalBlocker>
#include "AppData/AppData.h"

#pragma execution_character_set("utf-8")

PropertySetDlg::PropertySetDlg(PrintItem* printItem, QWidget* parent)
    : QDialog(parent), _printItem(printItem), _selectedSubIdx(-1)
{
	ui.setupUi(this);

	setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);

	ui.tabWidget->setTabText(0, "文本");
	_init();

	_showDisplayContent(printItem->itemCate() != ItemCate::QR);
	_showBarcodeContent(printItem->itemCate() != ItemCate::TXT);

	connect(ui.btn_addSub, &QPushButton::clicked, this, [this]() {
		SubStr sub;
		sub.content = "12345678";
		sub.relationalId = 0;
		sub.contentType = ContentType_Barcode | ContentType_Display;
		ui.listWidget_sub->addItem(sub.content);
		_printItemData.subStr.push_back(sub);
		_updateContent();
	});

	connect(ui.btn_up, &QPushButton::clicked, this, [this]() {
		if (!_hasSub() || _selectedSubIdx <= 0)
			return;

		const int idx = _selectedSubIdx - 1;
		_printItemData.subStr.swapItemsAt(_selectedSubIdx, idx);

		QListWidgetItem* a = _subWidget(idx);
		QListWidgetItem* b = _subWidget(idx + 1);
		if (nullptr == a || nullptr == b)
			return;

		const QString text1 = a->text();
		const QString text2 = b->text();
		a->setText(text2);
		b->setText(text1);

		ui.listWidget_sub->setCurrentRow(idx);
		_updateContent();
	});

	connect(ui.btn_down, &QPushButton::clicked, this, [this]() {
		if (!_hasSub() || _selectedSubIdx >= ui.listWidget_sub->count() - 1)
			return;

		const int idx = _selectedSubIdx + 1;
		_printItemData.subStr.swapItemsAt(_selectedSubIdx, idx);

		QListWidgetItem* a = _subWidget(idx - 1);
		QListWidgetItem* b = _subWidget(idx);
		if (nullptr == a || nullptr == b)
			return;

		const QString text1 = a->text();
		const QString text2 = b->text();
		a->setText(text2);
		b->setText(text1);

		ui.listWidget_sub->setCurrentRow(idx);
		_updateContent();
	});

	connect(ui.btn_delSub, &QPushButton::clicked, this, [this]() {
		// _selectedSubIdx == -1 时 remove(-1) 会越界写堆，必须先拦
		if (!_hasSub())
			return;

		const int idx = _selectedSubIdx;
		_printItemData.subStr.erase(_printItemData.subStr.begin() + idx);

		// 列表项由 QListWidget 拥有，takeItem 交还所有权后再删，避免 double free
		delete ui.listWidget_sub->takeItem(idx);

		_selectedSubIdx = -1;
		ui.listWidget_sub->clearSelection();
		ui.listWidget_sub->setCurrentRow(-1);

		_lockSubPropertyAll();
		_updateContent();
	});

	connect(ui.listWidget_sub, &QListWidget::currentRowChanged, this, [this](int currentRow) {
		_selectedSubIdx = currentRow;
		if (!_hasSub())
			return;

		auto item = _printItemData.subStr[currentRow];
		ui.textEdit_sub->setText(item.content);
		ui.textEdit_sub->setEnabled(true);

		ui.comboBox_dataSource->setCurrentText(item.dataSource.sourceCate);
		ui.textEdit_dataSource_fmt->setText(item.dataSource.dataFmt);
		ui.textEdit_dataSource_fmt->setReadOnly(item.dataSource.readOnly);

		ui.comboBox_relationalId->setCurrentText(QString::number(item.relationalId));
		_lockSubProperty(item.relationalId != 0);
		ui.comboBox_relationalId->setEnabled(true);
		ui.comboBox_dataSource->setEnabled(item.relationalId == 0);

		ui.checkBox_displayContent->setEnabled(true);
		ui.checkBox_barcodeContent->setEnabled(true);

		ui.btn_delSub->setEnabled(true);
		ui.btn_up->setEnabled(_selectedSubIdx > 0);
		ui.btn_down->setEnabled(_selectedSubIdx < ui.listWidget_sub->count() - 1);

		ui.checkBox_displayContent->setChecked(item.contentType & ContentType_Display);
		ui.checkBox_barcodeContent->setChecked(item.contentType & ContentType_Barcode);

		_updateContent();
	});

	connect(ui.comboBox_relationalId, &QComboBox::currentTextChanged, this, [this](const QString& txt) {
		if (!ui.comboBox_relationalId->hasFocus())
			return;
		if (!_hasSub())
			return;

		int id = txt.toInt();
		for (const auto& item : _printItem->getPrintItems())
		{
			if (item->getId() == id)
			{
				_printItemData.subStr[_selectedSubIdx].content = item->getContent();
				_printItemData.subStr[_selectedSubIdx].relationalId = id;

				int contentType = 0;
				if (ui.checkBox_barcodeContent->isChecked())
					contentType = contentType | ContentType_Barcode;
				if (ui.checkBox_displayContent->isChecked())
					contentType = contentType | ContentType_Display;

				_printItemData.subStr[_selectedSubIdx].contentType = contentType;
				_printItemData.subStr[_selectedSubIdx].dataSource = DataSource();
				ui.comboBox_dataSource->setCurrentText("固定");

				_syncSubText(_selectedSubIdx, item->getContent());
				ui.textEdit_sub->setText(item->getContent());
				break;
			}
		}
		ui.comboBox_dataSource->setEnabled(id == 0);
		_lockSubProperty(id != 0);
	});

	connect(ui.comboBox_dataSource, &QComboBox::currentTextChanged, this, [this](const QString& txt) {
		if (!ui.comboBox_dataSource->hasFocus())
			return;
		if (!_hasSub())
			return;

		_printItemData.subStr[_selectedSubIdx].dataSource.sourceCate = txt;

		for (const auto& d : _dataSource)
		{
			if (d.sourceCate == txt)
			{
				ui.textEdit_dataSource_fmt->setText(d.dataFmt);
				ui.textEdit_dataSource_fmt->setReadOnly(d.readOnly);
				_printItemData.subStr[_selectedSubIdx].dataSource.dataFmt = d.dataFmt;
				_printItemData.subStr[_selectedSubIdx].dataSource.readOnly = d.readOnly;
				break;
			}
		}
	});

	connect(ui.checkBox_barcodeContent, &QCheckBox::clicked, this, [this](bool checked) {
		if (!_hasSub())
			return;

		_printItemData.subStr[_selectedSubIdx].contentType =
		    checked ? _printItemData.subStr[_selectedSubIdx].contentType | ContentType_Barcode
		            : _printItemData.subStr[_selectedSubIdx].contentType & ~ContentType_Barcode;
		_updateContent();
	});

	connect(ui.checkBox_displayContent, &QCheckBox::clicked, this, [this](bool checked) {
		if (!_hasSub())
			return;

		_printItemData.subStr[_selectedSubIdx].contentType =
		    checked ? _printItemData.subStr[_selectedSubIdx].contentType | ContentType_Display
		            : _printItemData.subStr[_selectedSubIdx].contentType & ~ContentType_Display;
		_updateContent();
	});

	connect(ui.textEdit_sub, &QTextEdit::textChanged, this, [this]() {
		if (!_hasSub())
			return;

		auto& item = _printItemData.subStr[_selectedSubIdx];
		item.content = ui.textEdit_sub->toPlainText().trimmed();
		_syncSubText(_selectedSubIdx, item.content);
		_updateContent();
	});

	_lockSubPropertyAll();
}

PropertySetDlg::~PropertySetDlg() {}

QListWidgetItem* PropertySetDlg::_subWidget(int row) const
{
	if (row < 0 || row >= ui.listWidget_sub->count())
		return nullptr;
	return ui.listWidget_sub->item(row);
}

void PropertySetDlg::_syncSubText(int row, const QString& text)
{
	if (QListWidgetItem* w = _subWidget(row))
	{
		w->setText(text);
	}
}

void PropertySetDlg::setFont()
{
	_createFontWidget();
}

void PropertySetDlg::_createFontWidget()
{
	QWidget* w = new QWidget(ui.tabWidget);
	QVBoxLayout* layout = new QVBoxLayout();
	layout->setContentsMargins(0, 0, 0, 0);
	w->setLayout(layout);

	QFontDialog* dlg = new QFontDialog(this);
	// 内嵌时必须使用 Qt 自带对话框，系统原生字体对话框不能作为子控件显示
	dlg->setOptions(QFontDialog::NoButtons | QFontDialog::DontUseNativeDialog);
	dlg->setLocale(QLocale(QLocale::Chinese, QLocale::China));
	dlg->setCurrentFont(_printItemData.txtDisplay.font);
	layout->addWidget(dlg);

	QCheckBox* boldCheck = new QCheckBox("加粗", w);
	boldCheck->setChecked(_printItemData.txtDisplay.font.bold());
	layout->addWidget(boldCheck);

	ui.tabWidget->addTab(w, "字体");

	connect(dlg, &QFontDialog::currentFontChanged, this, [this, boldCheck](const QFont& font) {
		// 在字体样式中选择 Bold 时同步勾选；阻断信号避免来回设置字体
		QSignalBlocker blocker(boldCheck);
		boldCheck->setChecked(font.bold());
		_printItemData.txtDisplay.font = font;
	});

	connect(boldCheck, &QCheckBox::toggled, this, [this, dlg](bool checked) {
		QFont font = dlg->currentFont();
		font.setBold(checked);
		// PMingLiU 等字体没有 Bold 样式，setCurrentFont 会把粗体重置掉。
		// 粗体只写入打印数据，让 Qt/GDI 在绘制时合成，不回写对话框。
		_printItemData.txtDisplay.font = font;
	});
}

void PropertySetDlg::_init()
{
	_printItemData = *_printItem->getPrintItemData();
	ui.comboBox_relationalId->addItem("0");
	for (const auto& sub : _printItemData.subStr)
	{
		ui.listWidget_sub->addItem(sub.content);
	}

	for (const auto& item : _printItem->getPrintItems())
	{
		if (item->getId() != _printItem->getId())
		{
			ui.comboBox_relationalId->addItem(QString::number(item->getId()));
		}
	}

	QStringList lst = AppData::instance().labelFieldZHMapper.keys();
	for (const auto& d : lst)
	{
		_dataSource.push_back({d, "", true});
		ui.comboBox_dataSource->addItem(d);
	}

	_updateContent();
}

void PropertySetDlg::_lockSubProperty(bool bLock)
{
	ui.textEdit_sub->setEnabled(!bLock);
}

void PropertySetDlg::_lockSubPropertyAll()
{
	ui.textEdit_sub->setText("");
	ui.textEdit_sub->setEnabled(false);

	ui.comboBox_relationalId->setEnabled(false);
	ui.comboBox_dataSource->setEnabled(false);

	ui.checkBox_barcodeContent->setChecked(false);
	ui.checkBox_barcodeContent->setEnabled(false);

	ui.checkBox_displayContent->setChecked(false);
	ui.checkBox_displayContent->setEnabled(false);

	ui.btn_delSub->setEnabled(_selectedSubIdx != -1);
	ui.btn_up->setEnabled(false);
	ui.btn_down->setEnabled(false);
}

void PropertySetDlg::_updateContent()
{
	ui.textEdit_displayContent->setText(_printItemData.getDisplayContent());
	ui.textEdit_barcodeContent->setText(_printItemData.getContent());
}

void PropertySetDlg::_showBarcodeContent(bool bShow)
{
	ui.label_barcodeContent->setVisible(bShow);
	ui.checkBox_barcodeContent->setVisible(bShow);
	ui.textEdit_barcodeContent->setVisible(bShow);
}

void PropertySetDlg::_showDisplayContent(bool bShow)
{
	ui.label_displayContent->setVisible(bShow);
	ui.checkBox_displayContent->setVisible(bShow);
	ui.textEdit_displayContent->setVisible(bShow);
}
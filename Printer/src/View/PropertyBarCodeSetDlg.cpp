#include "PropertyBarCodeSetDlg.h"
#include "PropertyBarCodeWidget.h"
#include <QHash>

#pragma execution_character_set("utf-8")

PropertyBarCodeSetDlg::PropertyBarCodeSetDlg(PrintItem* printItem, QWidget* parent) : PropertySetDlg(printItem, parent)
{
	_init();
}

PropertyBarCodeSetDlg::~PropertyBarCodeSetDlg() {}

void PropertyBarCodeSetDlg::_init()
{
	w = new PropertyBarCodeWidget();
	ui.vLayout->addWidget(w);

	w->ui.lineEdit_vOffset->setText(QString::number(_printItemData.txtDisplay.vOffsetMM, 'f', 2));

	w->ui.comboBox_itemCate->addItems(ItemCateConvert::getItemCateBarCodeList());

	w->ui.comboBox_pos->addItem("无");
	w->ui.comboBox_pos->addItem("条码上方");
	w->ui.comboBox_pos->addItem("条码下方");
	w->ui.comboBox_pos->setCurrentText("条码下方");

	w->ui.comboBox_alignment->addItem("左对齐");
	w->ui.comboBox_alignment->addItem("右对齐");
	w->ui.comboBox_alignment->addItem("居中对齐");
	w->ui.comboBox_alignment->setCurrentText("居中对齐");

	_setTextPos(_printItemData.txtDisplay.txtPos);
	_setTextAlignment(_printItemData.txtDisplay.alignment);

	w->ui.comboBox_itemCate->setCurrentText(ItemCateConvert::getStrByItemCate(_printItemData.itemCate));

	connect(w->ui.lineEdit_vOffset, &QLineEdit::textChanged, this,
	        [&](const QString& txt) { _printItemData.txtDisplay.vOffsetMM = txt.toDouble(); });

	connect(w->ui.comboBox_itemCate, &QComboBox::currentTextChanged, this,
	        [&](const QString& txt) { _printItemData.itemCate = ItemCateConvert::getItemCateByStr(txt); });

	connect(w->ui.comboBox_pos, &QComboBox::currentTextChanged, this, [&](const QString& txt) {
		static const QHash<QString, TextPos> _textPosReverseMap = {
		    {"无", TextPos::NUL},
		    {"条码上方", TextPos::Top},
		    {"条码下方", TextPos::Bottom},
		};
		if (auto it = _textPosReverseMap.find(txt); it != _textPosReverseMap.end())
			_printItemData.txtDisplay.txtPos = it.value();
	});

	connect(w->ui.comboBox_alignment, &QComboBox::currentTextChanged, this, [&](const QString& txt) {
		static const QHash<QString, Qt::Alignment> _alignmentReverseMap = {
		    {"左对齐", Qt::AlignLeft},
		    {"右对齐", Qt::AlignRight},
		    {"居中对齐", Qt::AlignCenter},
		};
		if (auto it = _alignmentReverseMap.find(txt); it != _alignmentReverseMap.end())
			_printItemData.txtDisplay.alignment = it.value();
	});
}

void PropertyBarCodeSetDlg::_setTextPos(TextPos pos)
{
	static const QHash<int, QString> _textPosMap = {
	    {static_cast<int>(TextPos::NUL), "无"},
	    {static_cast<int>(TextPos::Top), "条码上方"},
	    {static_cast<int>(TextPos::Bottom), "条码下方"},
	};
	w->ui.comboBox_pos->setCurrentText(_textPosMap.value(static_cast<int>(pos)));
}

void PropertyBarCodeSetDlg::_setTextAlignment(Qt::Alignment alignment)
{
	static const QHash<Qt::Alignment, QString> _alignmentMap = {
	    {Qt::AlignLeft, "左对齐"},
	    {Qt::AlignRight, "右对齐"},
	    {Qt::AlignCenter, "居中对齐"},
	};
	w->ui.comboBox_alignment->setCurrentText(_alignmentMap.value(alignment));
}

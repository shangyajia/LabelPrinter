#pragma once

#include <QDialog>
#include "ui_PropertySetDlg.h"
#include "PrintItem.h"

class PropertySetDlg : public QDialog
{
	Q_OBJECT

public:
	PropertySetDlg(PrintItem* printItem, QWidget* parent = nullptr);
	virtual ~PropertySetDlg();

public:
	void setFont();

private:
	void _init();
	void _createFontWidget();
	void _lockSubProperty(bool bLock);
	void _lockSubPropertyAll();
	void _updateContent();
	void _showBarcodeContent(bool bShow);
	void _showDisplayContent(bool bShow);

	/// @brief 当前是否真的选中了一个子串。所有对 subStr[_selectedSubIdx] 的读写
	///        都必须先过这里，否则 -1 会越界写堆（QVector::remove(-1) 直接 UB）。
	bool _hasSub() const
	{
		return _selectedSubIdx >= 0 && _selectedSubIdx < static_cast<int>(_printItemData.subStr.size());
	}

	/// @brief 取列表项控件，越界返回 nullptr
	QListWidgetItem* _subWidget(int row) const;

	/// @brief 把 subStr 的内容写回列表项，越界/无控件时安全返回
	void _syncSubText(int row, const QString& text);

public:
	PrintItemData _printItemData;

protected:
	Ui::PropertySetDlgClass ui;
	PrintItem* _printItem;

	int _selectedSubIdx;
	std::vector<DataSource> _dataSource;
};

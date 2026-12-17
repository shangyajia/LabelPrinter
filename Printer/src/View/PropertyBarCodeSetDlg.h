#include "PropertySetDlg.h"
#include "Header.hpp"

class PropertyBarCodeWidget;

class PropertyBarCodeSetDlg : public PropertySetDlg
{
public:
	PropertyBarCodeSetDlg(PrintItem* printItem, QWidget* parent = nullptr);
	~PropertyBarCodeSetDlg();

private:
	void _init();
	void _setTextPos(TextPos pos);
	void _setTextAlignment(Qt::Alignment alignment);

private:
	PropertyBarCodeWidget* w;
};

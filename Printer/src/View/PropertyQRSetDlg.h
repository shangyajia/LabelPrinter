#include "PropertySetDlg.h"
#include "Header.hpp"

class PropertyQRWidget;
class PrinterPrivate;

class PropertyQRSetDlg : public PropertySetDlg
{
public:
	PropertyQRSetDlg(PrintItem* printItem, PrinterPrivate* pp, QWidget* parent = nullptr);
	~PropertyQRSetDlg();

	/// @brief 目标模块尺寸 X（mm）。由 PrintItemRegistry 在 OK 后按打印机 DPI
	///        反算元素边长。界面上以 mil 输入（1 mil = 0.0254 mm），取值 1~30。
	double moduleSizeMM = 0.0;

	void accept() override;

private:
	void _init();
	void _setErrorCorrectionLevel(QRSecurityLevel l);
	void _setInputMode(QRInputMode mode);

	/// @brief 按元素当前实际尺寸反推 X（mil，四舍五入并夹到 1~30）。
	///        拖拽改过大小后打开对话框，下拉框跟着显示实际值；算不出来回落 7。
	int _currentXMil() const;

private:
	PropertyQRWidget* w;
	PrinterPrivate* _pp = nullptr;
};

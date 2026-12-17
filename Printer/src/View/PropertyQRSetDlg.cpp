#include "PropertyQRSetDlg.h"
#include "PropertyQRWidget.h"
#include "PrintQRItem.h"
#include "PrinterPrivate.h"

#include <QHash>

#pragma execution_character_set("utf-8")

namespace
{
/// @brief 1 mil = 0.001 英寸 = 0.0254 mm
constexpr double kMilToMM = 0.0254;
/// @brief X 尺寸取值范围（mil）与默认值。7 mil ≈ 0.178mm，条码行业常用下限。
constexpr int kXSizeMin = 1;
constexpr int kXSizeMax = 30;
constexpr int kXSizeDefault = 7;
} // namespace

PropertyQRSetDlg::PropertyQRSetDlg(PrintItem* printItem, PrinterPrivate* pp, QWidget* parent)
    : PropertySetDlg(printItem, parent), _pp(pp)
{
	_init();
}

PropertyQRSetDlg::~PropertyQRSetDlg() {}

void PropertyQRSetDlg::_init()
{
	w = new PropertyQRWidget();
	ui.vLayout->addWidget(w);

	w->ui.comboBox_error_correction_level->addItem("L");
	w->ui.comboBox_error_correction_level->addItem("M");
	w->ui.comboBox_error_correction_level->addItem("Q");
	w->ui.comboBox_error_correction_level->addItem("H");

	w->ui.comboBox_input_mode->addItem("Data");
	w->ui.comboBox_input_mode->addItem("Unicode");
	w->ui.comboBox_input_mode->addItem("GS1");

	// X 尺寸：单个黑白模块的打印边长，单位 mil（1 mil = 0.0254mm），1~30。
	// 默认按"元素当前实际尺寸"反推：拖拽改过大小后再打开对话框，下拉框跟着实际值走；
	// 算不出来（新元素/编码失败）回落 7 mil。OK 后由 PrintItemRegistry 按
	// "当前内容+ECC 下的模块总数"反算元素边长，每模块恰好取整数个打印点。
	for (int i = kXSizeMin; i <= kXSizeMax; ++i)
	{
		w->ui.comboBox_xSize->addItem(QString::number(i));
	}
	w->ui.comboBox_xSize->setCurrentIndex(_currentXMil() - kXSizeMin);

	_setErrorCorrectionLevel(_printItemData.qrSecurityLevel);
	_setInputMode(_printItemData.qrInputMode);

	connect(w->ui.comboBox_error_correction_level, &QComboBox::currentTextChanged, this, [&](const QString& txt) {
		static const QHash<QString, QRSecurityLevel> _qrSecurityLevelReverseMap = {
		    {"L", QRSecurityLevel::L},
		    {"M", QRSecurityLevel::M},
		    {"Q", QRSecurityLevel::Q},
		    {"H", QRSecurityLevel::H},
		};
		if (auto it = _qrSecurityLevelReverseMap.find(txt); it != _qrSecurityLevelReverseMap.end())
			_printItemData.qrSecurityLevel = it.value();
	});

	connect(w->ui.comboBox_input_mode, &QComboBox::currentTextChanged, this, [&](const QString& txt) {
		static const QHash<QString, QRInputMode> _qrInputModeReverseMap = {
		    {"Data", QRInputMode::Data},
		    {"Unicode", QRInputMode::Unicode},
		    {"GS1", QRInputMode::GS1},
		};
		if (auto it = _qrInputModeReverseMap.find(txt); it != _qrInputModeReverseMap.end())
			_printItemData.qrInputMode = it.value();
	});
}

int PropertyQRSetDlg::_currentXMil() const
{
	if (!_pp)
		return kXSizeDefault;

	// 模块数按"当前内容+纠错+版本"算（含左右静区），与 PrintItemRegistry 的反算口径一致
	const int modules = PrintQRItem::designModuleCount(_printItemData);
	if (modules <= 0)
		return kXSizeDefault;

	// 元素当前宽（设计像素）→ 设计 mm → 单模块 mm → mil。
	// 注意：保存后 updateContent 的 snapDisplaySize 会把显示尺寸吸附到
	// "1 模块 = 1 屏幕像素"的整数倍（≈10mil 下限），小于 10mil 的 X 会被
	// 顶回 ~10mil，重开对话框显示的是吸附后的实际值
	const double widthMM = _pp->pix2mm(_printItemData.boundingRect.width(), Direction::H);
	if (widthMM <= 0.0)
		return kXSizeDefault;

	const int mil = qRound(widthMM / modules / kMilToMM);
	return qBound(kXSizeMin, mil, kXSizeMax);
}

void PropertyQRSetDlg::accept()
{
	// X 尺寸（mil）→ mm，交由 PrintItemRegistry 反算元素边长
	const int mil = w->ui.comboBox_xSize->currentText().toInt();
	moduleSizeMM = (mil >= kXSizeMin && mil <= kXSizeMax) ? mil * kMilToMM : kXSizeDefault * kMilToMM;

	PropertySetDlg::accept();
}

void PropertyQRSetDlg::_setErrorCorrectionLevel(QRSecurityLevel l)
{
	static const QHash<int, QString> _qrSecurityLevelMap = {
	    {static_cast<int>(QRSecurityLevel::L), "L"},
	    {static_cast<int>(QRSecurityLevel::M), "M"},
	    {static_cast<int>(QRSecurityLevel::Q), "Q"},
	    {static_cast<int>(QRSecurityLevel::H), "H"},
	};
	w->ui.comboBox_error_correction_level->setCurrentText(_qrSecurityLevelMap.value(static_cast<int>(l)));
}

void PropertyQRSetDlg::_setInputMode(QRInputMode mode)
{
	static const QHash<int, QString> _qrInputModeMap = {
	    {static_cast<int>(QRInputMode::Data), "Data"},
	    {static_cast<int>(QRInputMode::Unicode), "Unicode"},
	    {static_cast<int>(QRInputMode::GS1), "GS1"},
	};
	w->ui.comboBox_input_mode->setCurrentText(_qrInputModeMap.value(static_cast<int>(mode)));
}

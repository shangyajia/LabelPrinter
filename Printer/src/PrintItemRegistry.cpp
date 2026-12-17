#include "PrintItemRegistry.h"

#include "PrintBarcodeItem.h"
#include "PrintQRItem.h"
#include "PrintTextItem.h"
#include "PrintPictureItem.h"
#include "PrintLineItem.h"
#include "PrintRectItem.h"
#include "PrintEllipseItem.h"

#include "PrinterPrivate.h"
#include "undo/ContentCommand.h"

#include "View/PropertySetDlg.h"
#include "View/PropertyBarCodeSetDlg.h"
#include "View/PropertyQRSetDlg.h"
#include "View/RectPropertySetDlg.h"

#include "Utils.hpp"

#include <QMessageBox>

#include <QInputDialog>
#include <QFileDialog>

#pragma execution_character_set("utf-8")

std::map<ItemCate, PrintItemRegistry::Creator>& PrintItemRegistry::_creators()
{
	static std::map<ItemCate, Creator> map;
	return map;
}

PrintItem* PrintItemRegistry::create(ItemCate cate)
{
	auto& map = _creators();
	auto it = map.find(cate);
	if (it != map.end())
		return it->second(cate);
	return nullptr;
}

void PrintItemRegistry::registerCreator(ItemCate cate, Creator creator)
{
	_creators()[cate] = std::move(creator);
}

std::map<ItemCate, PrintItemRegistry::Editor>& PrintItemRegistry::_editors()
{
	static std::map<ItemCate, Editor> map;
	return map;
}

bool PrintItemRegistry::edit(ItemCate cate, PrintItem* item, PrinterPrivate* pp, QWidget* parent)
{
	auto& map = _editors();
	auto it = map.find(cate);
	if (it != map.end())
		return it->second(item, pp, parent);
	return false;
}

void PrintItemRegistry::registerEditor(ItemCate cate, Editor editor)
{
	_editors()[cate] = std::move(editor);
}

std::map<ItemCate, PrintItemRegistry::InitContent>& PrintItemRegistry::_initContents()
{
	static std::map<ItemCate, InitContent> map;
	return map;
}

QString PrintItemRegistry::initContent(ItemCate cate, QWidget* parent)
{
	auto& map = _initContents();
	auto it = map.find(cate);
	if (it != map.end())
		return it->second(parent);
	return QStringLiteral("12345678");
}

void PrintItemRegistry::registerInitContent(ItemCate cate, InitContent init)
{
	_initContents()[cate] = std::move(init);
}

// 静态初始化：程序启动时自动注册所有 PrintItem 类型
static struct _PrintItemRegistryInitializer
{
	_PrintItemRegistryInitializer()
	{
		// 所有条码码制共用同一个元素类：itemCate 只决定 zint 用哪种符号
		for (ItemCate cate : {ItemCate::Code128, ItemCate::Code39, ItemCate::EAN13, ItemCate::Code93, ItemCate::CodaBar,
		                      ItemCate::UPCA, ItemCate::UPCE})
		{
			PrintItemRegistry::registerCreator(cate, [](ItemCate c) -> PrintItem* { return new PrintBarcodeItem(c); });
		}

		PrintItemRegistry::registerCreator(ItemCate::QR, [](ItemCate) -> PrintItem* { return new PrintQRItem(); });
		PrintItemRegistry::registerCreator(ItemCate::TXT, [](ItemCate) -> PrintItem* { return new PrintTextItem(); });
		PrintItemRegistry::registerCreator(ItemCate::IMG,
		                                   [](ItemCate) -> PrintItem* { return new PrintPictureItem(); });
		PrintItemRegistry::registerCreator(ItemCate::LINE, [](ItemCate) -> PrintItem* { return new PrintLineItem(); });
		PrintItemRegistry::registerCreator(ItemCate::RECT, [](ItemCate) -> PrintItem* { return new PrintRectItem(); });
		PrintItemRegistry::registerCreator(ItemCate::CIRCLE,
		                                   [](ItemCate) -> PrintItem* { return new PrintEllipseItem(); });

		// 编辑策略注册
		PrintItemRegistry::registerEditor(
		    ItemCate::LINE, [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			    PrintItemData itemData = *item->getPrintItemData();
			    QString str = QInputDialog::getText(parent, "设置", "线宽", QLineEdit::Normal, itemData.content);
			    itemData.content = str;
			    ContentCommand* cmd = new ContentCommand(pp->_scene, item, itemData);
			    pp->_undoStack->push(cmd);
			    return true;
		    });
		PrintItemRegistry::registerEditor(
		    ItemCate::CIRCLE, [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			    PrintItemData itemData = *item->getPrintItemData();
			    QString str = QInputDialog::getText(parent, "设置", "线宽", QLineEdit::Normal, itemData.content);
			    itemData.content = str;
			    ContentCommand* cmd = new ContentCommand(pp->_scene, item, itemData);
			    pp->_undoStack->push(cmd);
			    return true;
		    });
		PrintItemRegistry::registerEditor(
		    ItemCate::RECT, [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			    RectPropertySetDlg dlg(item, parent);
			    if (QDialog::Accepted != dlg.exec())
			    {
				    dlg.close();
				    return false;
			    }
			    ContentCommand* cmd = new ContentCommand(pp->_scene, item, dlg._printItemData);
			    pp->_undoStack->push(cmd);
			    dlg.close();
			    return true;
		    });
		PrintItemRegistry::registerEditor(
		    ItemCate::TXT, [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			    PropertySetDlg dlg(item, parent);
			    dlg.setFont();
			    if (QDialog::Accepted != dlg.exec())
			    {
				    dlg.close();
				    return false;
			    }
			    ContentCommand* cmd = new ContentCommand(pp->_scene, item, dlg._printItemData);
			    pp->_undoStack->push(cmd);
			    dlg.close();
			    return true;
		    });
		PrintItemRegistry::registerEditor(
		    ItemCate::QR, [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			    PropertyQRSetDlg dlg(item, pp, parent);
			    if (QDialog::Accepted != dlg.exec())
			    {
				    dlg.close();
				    return false;
			    }

			    // 按"模块尺寸 X"反算元素边长：先算出该内容+纠错+版本下的基图模块数，
			    // 再把 X 换成整数个打印点、折算回设计 mm/场景像素。
			    // 一次 ContentCommand 同时改内容和尺寸，撤销时一并还原。
			    if (dlg.moduleSizeMM > 0.0)
			    {
				    const int modules = PrintQRItem::designModuleCount(dlg._printItemData);
				    const int dpi = pp->printerDpi();
				    const int xMil = qRound(dlg.moduleSizeMM / 0.0254);
				    if (modules <= 0)
				    {
					    QMessageBox::warning(parent, "二维码设置",
					                         "按 X 尺寸调整失败：当前内容编码失败，请检查内容与纠错级别设置");
				    }
				    else if (dpi > 0)
				    {
					    // 每模块取整数个打印点：n = round(X * dpi / 25.4)
					    const int dotsPerModule = qRound(dlg.moduleSizeMM * dpi / 25.4);
					    if (dotsPerModule < 1)
					    {
						    QMessageBox::warning(
						        parent, "二维码设置",
						        QString("X 尺寸 %1 mil 在 %2dpi 下不足 1 个打印点，已保持原尺寸").arg(xMil).arg(dpi));
					    }
					    else
					    {
						    // 设计 mm = 总打印点 / (dpi/25.4)；元素几何就是设计像素，
						    // mm2Pix 的结果直接用，不再乘视图缩放
						    const double sideMM = static_cast<double>(dotsPerModule) * modules / (dpi / 25.4);
						    const double sidePix = pp->mm2Pix(sideMM, Direction::H);

						    QRectF rect = dlg._printItemData.boundingRect;
						    rect.setSize(QSizeF(sidePix, sidePix));
						    dlg._printItemData.boundingRect = rect;
					    }
				    }
			    }

			    ContentCommand* cmd = new ContentCommand(pp->_scene, item, dlg._printItemData);
			    pp->_undoStack->push(cmd);
			    dlg.close();
			    return true;
		    });
		// 条码编辑器对所有码制注册：双击时按 item->itemCate() 查表，只注册 Code128
		// 会让改成 Code93/Code39/EAN13 等码制后双击无反应
		const auto editBarcode = [](PrintItem* item, PrinterPrivate* pp, QWidget* parent) -> bool {
			PropertyBarCodeSetDlg dlg(item, parent);
			dlg.setFont();
			if (QDialog::Accepted != dlg.exec())
			{
				dlg.close();
				return false;
			}
			// vOffsetPixel 与元素坐标同单位（设计像素），mm2Pix 的结果直接用
			dlg._printItemData.txtDisplay.vOffsetPixel =
			    pp->mm2Pix(dlg._printItemData.txtDisplay.vOffsetMM, Direction::H);
			ContentCommand* cmd = new ContentCommand(pp->_scene, item, dlg._printItemData);
			pp->_undoStack->push(cmd);
			dlg.close();
			return true;
		};
		for (ItemCate cate : {ItemCate::Code128, ItemCate::Code39, ItemCate::EAN13, ItemCate::Code93, ItemCate::CodaBar,
		                      ItemCate::UPCA, ItemCate::UPCE})
		{
			PrintItemRegistry::registerEditor(cate, editBarcode);
		}

		// 内容初始化策略注册
		PrintItemRegistry::registerInitContent(ItemCate::IMG, [](QWidget* parent) -> QString {
			QString dir = Utils::resourcePath("img");
			return QFileDialog::getOpenFileName(parent, "打开", dir, "Image Files (*.png *.jpg *.bmp)");
		});
		PrintItemRegistry::registerInitContent(ItemCate::LINE, [](QWidget*) -> QString { return QStringLiteral("2"); });
		PrintItemRegistry::registerInitContent(ItemCate::CIRCLE,
		                                       [](QWidget*) -> QString { return QStringLiteral("2"); });
		PrintItemRegistry::registerInitContent(ItemCate::RECT, [](QWidget*) -> QString { return QStringLiteral("2"); });
	}
} _init;
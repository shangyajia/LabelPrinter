#pragma once

#include <functional>
#include <map>
#include "Header.hpp"

class PrintItem;
class PrinterPrivate;
class QWidget;

/**
 * @brief PrintItem 注册表 — Registry 模式
 *
 * 集中管理 PrintItem 的创建、编辑和初始化策略：
 *   - Creator:  创建指定类型的 PrintItem 实例
 *   - Editor:   双击编辑回调（返回 true 表示已修改）
 *   - InitContent: 鼠标拖拽创建时的初始内容（如 IMG→打开文件对话框）
 *
 * 新增 ItemCate 只需在 PrintItemRegistry.cpp 的静态初始化器中注册即可。
 */
class PrintItemRegistry
{
public:
	using Creator = std::function<PrintItem*(ItemCate)>;
	using Editor = std::function<bool(PrintItem*, PrinterPrivate*, QWidget*)>;
	using InitContent = std::function<QString(QWidget* parent)>;

	static PrintItem* create(ItemCate cate);
	static void registerCreator(ItemCate cate, Creator creator);

	static bool edit(ItemCate cate, PrintItem* item, PrinterPrivate* pp, QWidget* parent);
	static void registerEditor(ItemCate cate, Editor editor);

	static QString initContent(ItemCate cate, QWidget* parent);
	static void registerInitContent(ItemCate cate, InitContent init);

private:
	static std::map<ItemCate, Creator>& _creators();
	static std::map<ItemCate, Editor>& _editors();
	static std::map<ItemCate, InitContent>& _initContents();
};
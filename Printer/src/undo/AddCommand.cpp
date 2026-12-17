#include "AddCommand.h"
#include <QGraphicsScene>
#include "../PrintItem.h"

AddCommand::AddCommand(QGraphicsScene* scene, PrintItem* item, QUndoCommand* parent)
    : QUndoCommand(parent), _scene(scene), _printItem(item), _itemInScene(true)
{
}

AddCommand::~AddCommand()
{
	if (!_itemInScene && _printItem)
	{
		// item 不在 scene 中（undo 被调用过），需要释放
		delete _printItem;
	}
}

void AddCommand::undo()
{
	if (nullptr == _scene)
		return;

	if (_printItem && _printItem->scene() == _scene)
	{
		_scene->removeItem(_printItem);
	}
	_itemInScene = false;
	_scene->update();
}

void AddCommand::redo()
{
	if (nullptr == _scene)
		return;

	// 交互式插入的元素在压栈前就已经在场景里了，重复 addItem 只会触发 Qt 警告
	if (_printItem && _printItem->scene() != _scene)
	{
		_scene->addItem(_printItem);
	}
	_itemInScene = true;
	_scene->update();
}
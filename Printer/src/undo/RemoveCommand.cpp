#include "RemoveCommand.h"
#include <QGraphicsScene>
#include "../PrintItem.h"

RemoveCommand::RemoveCommand(QGraphicsScene* scene, PrintItem* item, QUndoCommand* parent)
    : QUndoCommand(parent), _scene(scene), _printItem(item),
      _itemInScene(nullptr != item && nullptr != scene && item->scene() == scene)
{
}

RemoveCommand::~RemoveCommand()
{
	if (!_itemInScene && _printItem)
	{
		// item 不在 scene 中（redo 被调用过），需要释放
		delete _printItem;
		_printItem = nullptr;
	}
}

void RemoveCommand::undo()
{
	if (nullptr == _scene || nullptr == _printItem)
		return;

	// 幂等：已经在场景里就不再 addItem（重复添加会触发 Qt 警告且打乱 Z 序）
	if (_printItem->scene() != _scene)
	{
		_scene->addItem(_printItem);
	}

	_itemInScene = true;
	_scene->update();
}

void RemoveCommand::redo()
{
	if (nullptr == _scene || nullptr == _printItem)
		return;

	if (_printItem->scene() == _scene)
	{
		_scene->removeItem(_printItem);
	}

	_itemInScene = false;
	_scene->update();
}

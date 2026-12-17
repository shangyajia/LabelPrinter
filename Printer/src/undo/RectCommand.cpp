#include "RectCommand.h"
#include <QGraphicsScene>
#include "../PrintItem.h"

RectCommand::RectCommand(QGraphicsScene* scene, const QVector<RectCommandItem_t>& items, QUndoCommand* parent)
    : QUndoCommand(parent), _scene(scene), _items(items)
{
}

void RectCommand::undo()
{
	for (const auto& rectItem : _items)
	{
		rectItem.item->setRect(rectItem.oldRect);
	}
	_scene->update();
}

void RectCommand::redo()
{
	for (const auto& rectItem : _items)
	{
		rectItem.item->setRect(rectItem.newRect);
	}
	_scene->update();
}
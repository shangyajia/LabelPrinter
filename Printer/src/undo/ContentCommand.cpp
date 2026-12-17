#include "ContentCommand.h"
#include <QGraphicsScene>
#include "../PrintItem.h"

ContentCommand::ContentCommand(QGraphicsScene* scene, PrintItem* printItem, const PrintItemData& itemData,
                               QUndoCommand* parent)
    : QUndoCommand(parent), _scene(scene), _itemData(itemData), _printItem(printItem)
{
	_oldItemData = *printItem->getPrintItemData();
}

void ContentCommand::undo()
{
	_printItem->setPrintItemData(&_oldItemData);
	_scene->update();
}

void ContentCommand::redo()
{
	_printItem->setPrintItemData(&_itemData);
	_scene->update();
}
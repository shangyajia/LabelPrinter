#include "RotateCommand.h"
#include <QGraphicsScene>
#include "../PrintItem.h"

RotateCommand::RotateCommand(QGraphicsScene* scene, const QVector<RotateCommandItem_t>& items, QUndoCommand* parent)
	:QUndoCommand(parent)
	, _scene(scene)
	, _items(items)
{
}

void RotateCommand::undo()
{
	for (const auto& cmdItem : _items)
	{
		QPointF centerPos = cmdItem.item->boundingRect().center();
		cmdItem.item->setTransformOriginPoint(centerPos);
		cmdItem.item->setRotation(cmdItem.oldAngle);
	}
	_scene->update();
}

void RotateCommand::redo()
{
	for (const auto& cmdItem : _items)
	{
		QPointF centerPos = cmdItem.item->boundingRect().center();
		cmdItem.item->setTransformOriginPoint(centerPos);
		cmdItem.item->setRotation(cmdItem.newAngle);
	}
	_scene->update();
}
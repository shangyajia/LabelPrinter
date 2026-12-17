#pragma once

#include <QUndoCommand>
#include <QVector>

#include "../Header.hpp"

class QGraphicsScene;
class PrintItem;

class ContentCommand : public QUndoCommand
{
public:
	ContentCommand(QGraphicsScene* scene, PrintItem* printItem, const PrintItemData& itemData,
	               QUndoCommand* parent = nullptr);

	~ContentCommand() = default;

	void undo() override;

	void redo() override;

private:
	QGraphicsScene* _scene = nullptr;
	PrintItem* _printItem = nullptr;

	PrintItemData _itemData;
	PrintItemData _oldItemData;
};

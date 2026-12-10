#pragma once

#include <QUndoCommand>

class QGraphicsScene;
class PrintItem;

class RemoveCommand : public QUndoCommand
{
public:
	RemoveCommand(QGraphicsScene* scene, PrintItem* item, QUndoCommand* parent = nullptr);

	~RemoveCommand();

	void undo() override;

	void redo() override;

private:
	QGraphicsScene* _scene = nullptr;
	PrintItem* _printItem = nullptr;
	bool _itemInScene = true; // 追踪 item 是否在 scene 中
};

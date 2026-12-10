#pragma once

#include <QUndoCommand>

class QGraphicsScene;
class PrintItem;

class AddCommand : public QUndoCommand
{
public:
	AddCommand(QGraphicsScene* scene, PrintItem* item, QUndoCommand* parent = nullptr);

	~AddCommand();

	void undo() override;

	/// @brief 幂等：元素已在场景中时不再重复 addItem
	void redo() override;

private:
	QGraphicsScene* _scene = nullptr;
	PrintItem* _printItem = nullptr;
	bool _itemInScene = false; // 追踪 item 是否在 scene 中
};

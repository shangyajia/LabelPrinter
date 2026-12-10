#pragma once

#include <QUndoCommand>
#include <QVector>

class QGraphicsScene;
class PrintItem;

struct RotateCommandItem_t
{
	PrintItem* item = nullptr;
	double oldAngle = 0.0;
	double newAngle = 0.0;
};

class RotateCommand : public QUndoCommand
{
public:
	RotateCommand(QGraphicsScene* scene, const QVector<RotateCommandItem_t>& items, QUndoCommand* parent = nullptr);

	~RotateCommand() = default;

	void undo() override;

	void redo() override;

private:
	QGraphicsScene* _scene = nullptr;
	QVector<RotateCommandItem_t> _items;
};

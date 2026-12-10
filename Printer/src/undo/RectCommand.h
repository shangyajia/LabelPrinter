#pragma once

#include <QUndoCommand>
#include <QRectF>
#include <QVector>

class QGraphicsScene;
class PrintItem;

struct RectCommandItem_t
{
	PrintItem* item = nullptr;
	QRectF oldRect;
	QRectF newRect;
};

class RectCommand : public QUndoCommand
{
public:
	RectCommand(QGraphicsScene* scene, const QVector<RectCommandItem_t>& items, QUndoCommand* parent = nullptr);

	~RectCommand() = default;

	void undo() override;

	void redo() override;

private:
	QGraphicsScene* _scene = nullptr;
	QVector<RectCommandItem_t> _items;
};
#pragma once

#include <QUndoCommand>
#include <QSizeF>

class Printer;

class PaperCommand : public QUndoCommand
{
public:
	PaperCommand(Printer* printer, const QSizeF& oldSize, const QSizeF& newSize, QUndoCommand* parent = nullptr);

	~PaperCommand() = default;

	void undo() override;

	void redo() override;

private:
	QSizeF _oldSize;
	QSizeF _newSize;
	QSize _widgetSize;
	Printer* _printer = nullptr;
};

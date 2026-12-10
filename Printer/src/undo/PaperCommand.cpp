#include "PaperCommand.h"
#include <QGraphicsScene>
#include "../View/Printer.h"

PaperCommand::PaperCommand(Printer* printer, const QSizeF& oldSize, const QSizeF& newSize, QUndoCommand* parent)
	:QUndoCommand(parent)
	, _printer(printer)
	, _oldSize(oldSize)
	, _newSize(newSize)
{
}

void PaperCommand::undo()
{
	_printer->_setPaperSize(_oldSize.width(), _oldSize.height());
}

void PaperCommand::redo()
{
	_printer->_setPaperSize(_newSize.width(), _newSize.height());
}
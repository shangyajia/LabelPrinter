#include "MyPrintView.h"
#include <QMouseEvent>
#include <QDateTime>
#include <QDebug>

#include "View/Printer.h"
#include "PrinterPrivate.h"

MyPrintView::MyPrintView(QWidget* parent) : QGraphicsView(parent), _pressMsec(0), _printer(nullptr)
{
	setMouseTracking(true);
	installEventFilter(this);
	this->setAlignment(Qt::AlignLeft | Qt::AlignTop);
}

void MyPrintView::setPrinter(Printer* printer)
{
	_printer = printer;
}

bool MyPrintView::eventFilter(QObject* obj, QEvent* event)
{
	if (event->type() == QEvent::Enter)
	{
		// setPrinter() 之前也可能收到 Enter（控件先创建后注入视图）
		if (nullptr != _printer && _printer->_printPrivate->_state != ItemCate::NUL)
		{
			// setCursor(QCursor(Qt::CrossCursor));
			viewport()->setCursor(QCursor(Qt::CrossCursor));
		}
	}
	return QObject::eventFilter(obj, event);
}

void MyPrintView::mouseMoveEvent(QMouseEvent* event)
{
	// 发场景坐标：视图缩放只影响显示，几何一律按设计像素处理
	emit mouseMoveSignal(mapToScene(event->pos()));

	QGraphicsView::mouseMoveEvent(event);
}

void MyPrintView::mousePressEvent(QMouseEvent* event)
{
	if (nullptr == _printer)
		return QGraphicsView::mousePressEvent(event);

	if (_printer->_printPrivate->_state != ItemCate::NUL)
	{
		// 先不记撤销：用户可能取消插入，见 Printer::_printViewMouseReleaseEvent
		PrintItem* printItem = _printer->_printPrivate->addPrintItem(_printer->_printPrivate->_state, false);
		if (nullptr == printItem)
			return;

		const QPointF pt = mapToScene(event->pos());
		printItem->setRect(QRectF(pt, pt));
		_printer->_printPrivate->_currentPrintItem = printItem;
	}

	QGraphicsView::mousePressEvent(event);

	if (event->buttons() & Qt::LeftButton)
	{
		emit mousePressSignal(mapToScene(event->pos()));
	}
}

void MyPrintView::mouseReleaseEvent(QMouseEvent* event)
{
	if (event->button() == Qt::LeftButton)
	{
		// setCursor(QCursor(Qt::ArrowCursor));
		viewport()->setCursor(QCursor(Qt::ArrowCursor));
		emit mouseReleaseSignal();
	}

	QGraphicsView::mouseReleaseEvent(event);
}

void MyPrintView::keyPressEvent(QKeyEvent* event)
{
	if (event->modifiers() == Qt::ControlModifier)
	{
		static const QHash<int, void (MyPrintView::*)()> _ctrlMap = {
		    {Qt::Key_C, &MyPrintView::copySignal},      {Qt::Key_V, &MyPrintView::pasteSignal},
		    {Qt::Key_A, &MyPrintView::selectAllSignal}, {Qt::Key_Z, &MyPrintView::undoSignal},
		    {Qt::Key_Y, &MyPrintView::redoSignal},      {Qt::Key_S, &MyPrintView::saveSignal},
		};
		auto it = _ctrlMap.find(event->key());
		if (it != _ctrlMap.end())
			(this->*it.value())();
	}
	else
	{
		static const QHash<int, void (MyPrintView::*)()> _keyMap = {
		    {Qt::Key_Delete, &MyPrintView::deleteSignal},  {Qt::Key_Escape, &MyPrintView::escSignal},
		    {Qt::Key_Left, &MyPrintView::keyLeftSignal},   {Qt::Key_Up, &MyPrintView::keyUpSignal},
		    {Qt::Key_Right, &MyPrintView::keyRightSignal}, {Qt::Key_Down, &MyPrintView::keyDownSignal},
		};
		auto it = _keyMap.find(event->key());
		if (it != _keyMap.end())
			(this->*it.value())();
		else
			_pressMsec = QDateTime::currentDateTime().toMSecsSinceEpoch();
	}
	QGraphicsView::keyPressEvent(event);
}

void MyPrintView::keyReleaseEvent(QKeyEvent* event)
{

	QGraphicsView::keyReleaseEvent(event);
}
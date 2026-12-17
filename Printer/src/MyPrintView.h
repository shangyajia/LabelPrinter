#pragma once

#include <QGraphicsView>

class Printer;
class MyPrintView : public QGraphicsView
{
	Q_OBJECT

public:
	MyPrintView(QWidget* parent = nullptr);
	void setPrinter(Printer* printer);

signals:
	// 场景坐标（设计像素），已由 mapToScene 换算，与视图缩放无关
	void mousePressSignal(const QPointF& scenePos);
	void mouseMoveSignal(const QPointF& scenePos);
	void mouseReleaseSignal();

	void copySignal();
	void pasteSignal();
	void deleteSignal();
	void selectAllSignal();
	void saveSignal();
	void escSignal();

	void keyLeftSignal();
	void keyUpSignal();
	void keyRightSignal();
	void keyDownSignal();

	void undoSignal();
	void redoSignal();

protected:
	virtual void mouseMoveEvent(QMouseEvent* event) override;
	virtual void mousePressEvent(QMouseEvent* event) override;
	virtual void mouseReleaseEvent(QMouseEvent* event) override;
	virtual bool eventFilter(QObject* obj, QEvent* event) override;

	virtual void keyPressEvent(QKeyEvent* event) override;
	virtual void keyReleaseEvent(QKeyEvent* event) override;

private:
	Printer* _printer;
	qint64 _pressMsec;       // 键盘按下毫秒
	const int SPAN_TIME = 5; // 一个按键按下到释放的时间 小于等于则是扫码，大于则是手动输入
	QString _scannerContent;
};

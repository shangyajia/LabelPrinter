#include "DebouncerLineEdit.h"

DebouncerLineEdit::DebouncerLineEdit(QWidget* parent)
	: QLineEdit(parent)
{
	connect(this, &QLineEdit::textChanged, this, &DebouncerLineEdit::onTextChanged);

	connect(&_timer, &QTimer::timeout, this, [this]() {
		_timer.stop();
		emit txtChanged(_text);
		});

	_timer.setInterval(500);
}

void DebouncerLineEdit::onTextChanged(const QString& text)
{
	_text = text;
	// start() 本身就会重置计时（停掉再启），不需要先判 isActive() 再 stop()
	_timer.start();
}
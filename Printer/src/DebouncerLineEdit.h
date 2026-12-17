#pragma once

#include <QLineEdit>
#include <QTimer>

class DebouncerLineEdit : public QLineEdit
{
	Q_OBJECT
public:
	explicit DebouncerLineEdit(QWidget* parent = nullptr);
	~DebouncerLineEdit() = default;

private slots:
	void onTextChanged(const QString& text);

signals:
	void txtChanged(const QString& txt);

private:
	QTimer _timer;
	QString _text;
};

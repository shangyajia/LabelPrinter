#pragma once
#include <QObject>

class AppEvent : public QObject
{
	Q_OBJECT

private:
	AppEvent() = default;

public:
	static AppEvent* instance()
	{
		static AppEvent _instance;
		return &_instance;
	}

signals:
	void printSignal(int id);
	void openFile(const QString& custID, const QString& pol, const QString& pkgType);
};
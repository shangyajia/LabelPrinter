#include "PricerLabel.h"
#include <QtWidgets/QApplication>

int main(int argc, char* argv[])
{
	QApplication a(argc, argv);
	PricerLabel w;
	w.show();
	return a.exec();
}
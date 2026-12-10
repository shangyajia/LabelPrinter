#pragma once

#include <QWidget>
#include "ui_PropertyBarCodeWidget.h"

class PropertyBarCodeWidget : public QWidget
{
	Q_OBJECT

public:
	PropertyBarCodeWidget(QWidget* parent = nullptr);
	~PropertyBarCodeWidget();

public:
	Ui::PropertyBarCodeWidgetClass ui;
};

#pragma once

#include <QWidget>
#include "ui_PropertyQRWidget.h"

class PropertyQRWidget : public QWidget
{
	Q_OBJECT

public:
	PropertyQRWidget(QWidget* parent = nullptr);
	~PropertyQRWidget();

public:
	Ui::PropertyQRWidgetClass ui;
};

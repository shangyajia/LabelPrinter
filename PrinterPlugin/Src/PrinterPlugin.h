#pragma once

#include "printerplugin_global.h"
#include <QObject>
#include "IPrinter.h"

#include <QPrinter>
#include <QPainter>
#include <QPrintPreviewDialog>
#include <QPrintDialog>
#include <QPageSetupDialog>
#include <memory>

class PRINTERPLUGIN_EXPORT PrinterPlugin :public QObject, public IPrinter
{
	Q_OBJECT
		Q_PLUGIN_METADATA(IID "com.yaj.printerplugin")
		Q_INTERFACES(IPrinter)

public:
	PrinterPlugin();
	~PrinterPlugin();

	void  print(QImage& image) override;

	void printerSet(QImage& image) override;

	void printerPageSet() override;

	void  printPreview(QImage& image) override;

	const PrinterParam& getPrinterParams() const override;

	void setPrinterParams(const PrinterParam& params) override;

	int getSupportDpi() override;

	int getScreenDpi() override;

private slots:
	void previewSlot(QPrinter* printer);

private:
	void _setPrinterParams();
	void _setPrintImage(QImage& img);

private:
	PrinterParam m_params;
	QImage m_image;
	std::unique_ptr<QPrinter> m_pPrinter;
	int m_defaultDPi;
};

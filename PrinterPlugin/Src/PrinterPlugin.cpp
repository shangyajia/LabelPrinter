#include "PrinterPlugin.h"
#include <QDebug>

PrinterPlugin::PrinterPlugin()
{
	m_pPrinter = std::make_unique<QPrinter>();
	m_defaultDPi = m_pPrinter->resolution();
	m_pPrinter->setFullPage(true);
}

PrinterPlugin::~PrinterPlugin() {}

void PrinterPlugin::print(QImage& image)
{
	QPainter painter;

	const auto& resolutions = m_pPrinter->supportedResolutions();
	if (resolutions.isEmpty())
		return;
	int dpi = resolutions[0];

	m_pPrinter->setResolution(dpi);

	if (!painter.begin(m_pPrinter.get()))
		return;

	painter.drawImage(0, 0, image);

	painter.end();
}

void PrinterPlugin::printerSet(QImage& img)
{
	QPrintDialog printDialog(m_pPrinter.get());

	if (printDialog.exec() == QDialog::Accepted)
	{
		auto layout = m_pPrinter->pageLayout();
		QRectF rect = layout.fullRect(QPageLayout::Unit::Millimeter);
		m_params.pageWidth = rect.width();
		m_params.pageHeight = rect.height();
		m_params.layoutOrientation = layout.orientation();
		print(img);
	}
}

void PrinterPlugin::printerPageSet()
{
	QPageSetupDialog pageSetUpdlg(m_pPrinter.get());

	if (pageSetUpdlg.exec() == QDialog::Accepted)
	{
		auto m = m_pPrinter->margins();
		m_params.marginLeft = m.left;
		m_params.marginBottom = m.bottom;
		m_params.marginTop = m.top;
		m_params.marginRight = m.right;
		m_params.pageOrientation = m_pPrinter->orientation();
	}
}

void PrinterPlugin::printPreview(QImage& image)
{
	if (image.isNull())
		return;

	_setPrintImage(image);
	QPrintPreviewDialog previewDialog(m_pPrinter.get());
	connect(&previewDialog, SIGNAL(paintRequested(QPrinter*)), this, SLOT(previewSlot(QPrinter*)));
	previewDialog.exec();
}

void PrinterPlugin::previewSlot(QPrinter* printer)
{
	QPainter painterPixmap;
	if (!painterPixmap.begin(printer))
		return;
	painterPixmap.drawImage(0, 0, m_image);
	painterPixmap.end();
}

void PrinterPlugin::_setPrintImage(QImage& img)
{
	m_image = img;
}

const PrinterParam& PrinterPlugin::getPrinterParams() const
{
	return m_params;
}

int PrinterPlugin::getSupportDpi()
{
	if (!m_pPrinter)
		return 0;
	return m_pPrinter->supportedResolutions().value(0, 0);
}

int PrinterPlugin::getScreenDpi()
{
	return m_defaultDPi;
}

void PrinterPlugin::setPrinterParams(const PrinterParam& params)
{
	m_params = params;
	_setPrinterParams();
}

void PrinterPlugin::_setPrinterParams()
{
	m_pPrinter->setColorMode(QPrinter::GrayScale);

	//

	// auto layout = m_pPrinter->pageLayout();
	//
	// layout.setOrientation(m_params.layoutOrientation == 0 ? QPageLayout::Orientation::Portrait :
	// QPageLayout::Orientation::Landscape);
	//
	// bool bRet = m_pPrinter->setPageLayout(layout);

	// m_pPrinter->setOutputFormat(QPrinter::NativeFormat);

	m_pPrinter->setPageSizeMM(QSizeF(m_params.pageWidth, m_params.pageHeight));

	m_pPrinter->setPaperSize(QSizeF(m_params.pageWidth, m_params.pageHeight), QPrinter::Unit::Millimeter);

	m_pPrinter->setPageMargins(m_params.marginLeft, m_params.marginTop, m_params.marginRight, m_params.marginBottom,
	                           QPrinter::Unit::Millimeter);

	m_pPrinter->setOrientation(m_params.pageOrientation == 0 ? QPrinter::Portrait : QPrinter::Landscape);
}
#pragma once
#include <QObject>
#include <QImage>

struct PrinterParam
{
	int pageWidth = 0;  // width mm
	int pageHeight = 0; // height mm

	int pageOrientation = 0;

	float marginLeft = 0.0f;
	float marginTop = 0.0f;
	float marginRight = 0.0f;
	float marginBottom = 0.0f;

	// QPageLayout::Portrait		0	The page size is used in its default orientation
	// QPageLayout::Landscape	1	The page size is rotated through 90 degrees
	int layoutOrientation = 0;

	float labelWidth = 10.0f;
	float labelHeight = 10.0f;
};

class IPrinter
{
public:
	IPrinter() = default;
	virtual ~IPrinter() = default;

	virtual void print(QImage& image) = 0;

	virtual void printerSet(QImage& image) = 0;

	virtual void printerPageSet() = 0;

	virtual void printPreview(QImage& image) = 0;

	virtual const PrinterParam& getPrinterParams() const = 0;

	virtual void setPrinterParams(const PrinterParam& params) = 0;

	virtual int getSupportDpi() = 0;

	virtual int getScreenDpi() = 0;
};

#define PRINTERPLUGININTERFACE_IID "com.yaj.printerplugin"

Q_DECLARE_INTERFACE(IPrinter, PRINTERPLUGININTERFACE_IID)
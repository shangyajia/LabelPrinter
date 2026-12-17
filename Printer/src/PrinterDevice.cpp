#include "PrinterDevice.h"
#include <QPrinter>
#include <QPainter>
#include <QDebug>
#include <QDateTime>
#include <QThread>
#include <windows.h>
#include <winspool.h>

PrinterDevice::PrinterDevice()
{
	const QPrinterInfo printInfo = QPrinterInfo::defaultPrinter();

	if (!printInfo.isNull())
	{
		_printer = new QPrinter(printInfo, QPrinter::PrinterResolution);

		_printer->setColorMode(QPrinter::GrayScale);
		_printer->setPageMargins(0, 0, 0, 0, QPrinter::Millimeter);
		_printer->setFullPage(true); // true 支持在整个页面上绘制；否则将绘制限制在设备的可打印区域
		// 1 英寸 = 25.4 mm。之前写 24.5，等于把整页内容以左上角为原点放大 3.67%，
		// 40mm 高的标签底部会多出约 1.5mm，叠加标签间隙后正好压到缝隙上。
		_mmToDot = _printer->resolution() / 25.4;
	}
	else
	{
		qWarning("PrinterDevice: 未找到默认打印机");
	}
}

PrinterDevice::~PrinterDevice()
{
	delete _printer; // delete nullptr 是安全的
	_printer = nullptr;
}

bool PrinterDevice::isNull() const
{
	return _printer == nullptr;
}

QString PrinterDevice::printerName() const
{
	if (_printer == nullptr)
		return "Not installed Printer";

	return _printer->printerName();
}

int PrinterDevice::dpi() const
{
	if (_printer == nullptr)
		return 0;
	return _printer->resolution();
}

bool PrinterDevice::setPaperSize(double w, double h)
{
	if (_printer == nullptr)
		return false;

	if (w <= 0.0 || h <= 0.0)
	{
		qWarning("PrinterDevice::setPaperSize: 纸张尺寸非法 %.2f x %.2f mm", w, h);
		return false;
	}

	_printer->setPageSizeMM(QSizeF(w, h));
	return true;
}

double PrinterDevice::mm2Dot() const
{
	return _mmToDot;
}

PrinterDevice::PrintConfirm PrinterDevice::confirmJob(const QString& docName, int waitMs, int& pages, QString& detail)
{
	pages = 0;
	detail.clear();

	if (nullptr == _printer)
	{
		detail = "未配置打印机";
		return PrintConfirm::NoPrinter;
	}

	HANDLE hPrinter = nullptr;
	if (!OpenPrinterW(const_cast<wchar_t*>(reinterpret_cast<const wchar_t*>(printerName().utf16())), &hPrinter,
	                  nullptr))
	{
		detail = QString("打不开打印队列，错误码 %1").arg(GetLastError());
		return PrintConfirm::NoPrinter;
	}

	// 在队列里按作业名找回本批作业；Level 2 才带 Status / PagesPrinted / TotalPages
	const auto findJob = [hPrinter, &docName](JOB_INFO_2W& out) -> bool {
		DWORD needed = 0, returned = 0;
		EnumJobsW(hPrinter, 0, 0xFFFFFFFF, 2, nullptr, 0, &needed, &returned);
		if (0 == needed)
			return false;

		QByteArray buffer(int(needed), 0);
		if (!EnumJobsW(hPrinter, 0, 0xFFFFFFFF, 2, reinterpret_cast<LPBYTE>(buffer.data()), needed, &needed,
		               &returned) ||
		    0 == returned)
		{
			return false;
		}

		auto* jobs = reinterpret_cast<JOB_INFO_2W*>(buffer.data());
		for (DWORD i = 0; i < returned; ++i)
		{
			if (docName == QString::fromWCharArray(jobs[i].pDocument))
			{
				out = jobs[i];
				return true;
			}
		}
		return false;
	};

	bool seenQueued = false;
	const qint64 startAt = QDateTime::currentMSecsSinceEpoch();
	const qint64 deadline = startAt + qMax(0, waitMs);

	for (;;)
	{
		JOB_INFO_2W job{};
		if (findJob(job))
		{
			seenQueued = true;
			pages = int(job.PagesPrinted > 0 ? job.PagesPrinted : job.TotalPages);

			if (job.Status & (JOB_STATUS_DELETED | JOB_STATUS_ERROR | JOB_STATUS_OFFLINE | JOB_STATUS_PAPEROUT |
			                  JOB_STATUS_USER_INTERVENTION))
			{
				ClosePrinter(hPrinter);
				detail = QString("打印队列状态 0x%1（卡纸/缺纸/脱机/作业被删除）").arg(job.Status, 0, 16);
				return PrintConfirm::Failed;
			}

			if (job.Status & JOB_STATUS_PRINTED)
			{
				ClosePrinter(hPrinter);
				return PrintConfirm::Printed;
			}
		}
		else if (seenQueued)
		{
			// 入过队又消失：spooler 完成打印后即删除，视为已出纸
			ClosePrinter(hPrinter);
			return PrintConfirm::Printed;
		}
		else if (QDateTime::currentMSecsSinceEpoch() - startAt > 1500)
		{
			// 刚 end() 时作业可能还没入队，给它 1.5 秒再下结论，避免误报
			ClosePrinter(hPrinter);
			detail = "打印队列里找不到该作业（驱动未入队或已被清理）";
			return PrintConfirm::NotQueued;
		}

		if (QDateTime::currentMSecsSinceEpoch() >= deadline)
		{
			ClosePrinter(hPrinter);
			return PrintConfirm::StillPrinting;
		}

		QThread::msleep(200);
	}
}

QPrinter* PrinterDevice::printer()
{
	return _printer;
}

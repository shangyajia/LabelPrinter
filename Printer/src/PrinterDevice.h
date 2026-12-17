#pragma once

#include <QPrinterInfo>
#include <QImage>
#include <QPrinter>

class QPrinter;

/**
 * @brief 默认打印机封装（一个 QPrinter 对应一次打印作业）。
 *
 * 持有裸 QPrinter*，必须禁止拷贝：拷贝后两个对象会 delete 同一个指针。
 */
class PrinterDevice
{
public:
	PrinterDevice();
	~PrinterDevice();

	PrinterDevice(const PrinterDevice&) = delete;
	PrinterDevice& operator=(const PrinterDevice&) = delete;

	bool isNull() const;
	QString printerName() const;
	int dpi() const;

	/// @brief 设置自定义纸张（mm）。驱动可能忽略，真正是否生效由 PrintJob 回读 pageRect 判断。
	bool setPaperSize(double w, double h);

	/// @brief 每毫米多少打印点 = 驱动分辨率 / 25.4（G-3106 = 300dpi → 11.81）
	double mm2Dot() const;

	/// @brief 出纸确认的结果
	enum class PrintConfirm
	{
		NoPrinter,     ///< 没有可用打印机 / 打不开队列
		NotQueued,     ///< 队列里找不到该作业（驱动未入队或已被清理）
		StillPrinting, ///< 已提交，仍在队列中（后台继续打）
		Printed,       ///< 队列报告已打印完成
		Failed         ///< 卡纸/缺纸/脱机/被删除
	};

	/// @brief 轮询打印队列，确认真实出纸情况。
	/// @param docName 作业名（QPrinter::setDocName 设置的值）
	/// @param waitMs  最长等待时间；到点仍排队就返回 StillPrinting，不无限阻塞
	/// @param pages   输出驱动报告的页数
	/// @param detail  输出失败原因等可读信息
	PrintConfirm confirmJob(const QString& docName, int waitMs, int& pages, QString& detail);

	QPrinter* printer();

private:
	QPrinter* _printer = nullptr;

	// 分辨率/25.4  每毫米多少打印点。分辨率来自驱动（POSTEK G-3106 = 300dpi），程序动态读取，换打印机不用改代码
	double _mmToDot = 0.0;
};

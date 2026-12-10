#include "EdgecorePrint.h"
#include <QMessageBox>
#include <QJsonDocument>
#include <QProcess>
#include <QFile>
#include <vector>
#include "Utils.hpp"
#include "../../AppData/AppData.h"
#include "../../PrinterPrivate.h"
#include "View/ComDlg.h"
#include "PrintRelation.h"

#pragma execution_character_set("utf-8")

EdgecorePrint::EdgecorePrint(PrinterPrivate* pp)
	:IRemotePrint(pp)
{
}

void EdgecorePrint::print()
{
	Property_t udePn{ "UDE成品料號","" };
	Property_t sn{ "开始流水号","" };
	Property_t printCnt{ "打印数量","1" };

	std::vector<Property_t*> props{ &udePn ,&sn,&printCnt };	

	ComDlg dlg(props,AppData::instance().mainWidget);
	dlg.exec();

	if (udePn.val.isEmpty()) return;

	if (12 != sn.val.length())
	{
		QMessageBox::critical(AppData::instance().mainWidget, "错误", "流水码长度必须是12位");
		return;
	}

	bool bOk = false;
	int cnt = printCnt.val.toInt(&bOk);
	if (!bOk || cnt <= 0)
	{
		QMessageBox::critical(AppData::instance().mainWidget, "错误", "打印数量必须是大于0的整数");
		return;
	}

	QString errMsg = _printRemote(udePn.val, sn.val, cnt);
	if (!errMsg.isEmpty())
	{
		QMessageBox::critical(AppData::instance().mainWidget, "错误", errMsg);
	}
}

QString EdgecorePrint::_printRemote(const QString& udePn, const QString& startSN, int cnt)
{

	QString exePath = Utils::resourcePath("EdgeCore.exe");

	if (!QFile::exists(exePath))
	{
		return QString("未找到 EdgeCore.exe：%1").arg(exePath);
	}

	QProcess proc;
	// 直接启动 exe，避免经 cmd.exe 时路径含空格被拆分；传入客户代码与包装类型供 EdgeCore 打印
	proc.start(exePath, QStringList() << udePn);

	if (!proc.waitForStarted(2000))
	{
		// 启动失败（路径不存在、无权限等）
		return QString("启动 EdgeCore.exe 失败：%1").arg(proc.errorString());
	}

	if (!proc.waitForFinished(30000))
	{
		proc.kill();
		// kill 之后要确认真的退出了，否则后面的读管道拿不到完整数据
		if (!proc.waitForFinished(1000))
		{
			return "EdgeCore.exe 执行超时，且无法结束该进程";
		}
		return "EdgeCore.exe 执行超时";
	}

	const QByteArray stderrBytes = proc.readAllStandardError();
	const QByteArray stdoutBytes = proc.readAllStandardOutput();

	// 以退出码判定成败：控制台程序常往 stderr 打调试信息，
	// 只要有 stderr 就报失败会误报（之前就是这样）
	if (proc.exitStatus() != QProcess::NormalExit || 0 != proc.exitCode())
	{
		QString errStr = QString::fromLocal8Bit(stderrBytes).trimmed();
		if (errStr.isEmpty()) errStr = QString::fromLocal8Bit(stdoutBytes).trimmed();

		return errStr.isEmpty()
			? QString("EdgeCore.exe 执行失败（退出码 %1）").arg(proc.exitCode())
			: errStr;
	}

	QString JsonStr = QString::fromLocal8Bit(stdoutBytes);

	QJsonParseError parseErr;
	const QJsonDocument jsonDoc = QJsonDocument::fromJson(JsonStr.toUtf8(), &parseErr);
	if (QJsonParseError::NoError != parseErr.error || !jsonDoc.isObject())
	{
		return QString("EdgeCore.exe 返回内容无法解析：%1").arg(parseErr.errorString());
	}

	QJsonObject obj = jsonDoc.object();

	if (obj.isEmpty())
	{
		return "查无可打的条码！";
	}

	// 12 位流水码 = 6 位前缀 + 6 位序号；序号从用户输入的后 6 位起算
	if (12 != startSN.length())
	{
		return "流水码长度必须是12位";
	}

	const QString prefix = startSN.left(6);
	bool bOk = false;
	const int startNo = startSN.right(6).toInt(&bOk);
	if (!bOk)
	{
		return "流水码后6位必须是数字";
	}
	if (startNo + cnt - 1 > 999999)
	{
		return QString("流水号超出范围：起始 %1 + 打印 %2 张，后6位最大 999999").arg(startNo).arg(cnt);
	}

	DepGraph deps;
	deps.build();

	// 整批合成一个打印作业，作业内 newPage 逐页推进；不再每张一次 StartDoc/EndDoc
	PrinterPrivate::PrintJob job(_printerPrv);
	if (!job.isValid())
	{
		return "打印机初始化失败，请检查默认打印机是否为标签打印机";
	}

	for (int i = 0; i < cnt; i++)
	{
		obj["Sn"] = prefix + QString("%1").arg(startNo + i, 6, 10, QChar('0'));

		QString err;
		for (const auto& item : PrintItem::getPrintItems())
		{
			if (item->updateDataFrmSource(obj, err))
			{
				deps.seed(item->getId());
			}

			// 映射失败就中断，别拿上一张的旧内容打出去
			if (!err.isEmpty())
			{
				return QString("第 %1 张标签数据映射失败：%2").arg(i + 1).arg(err);
			}
		}

		deps.propagate();

		// 打印失败必须中断：这张标签就是丢了，不能报成功
		if (!job.printPage())
		{
			return QString("第 %1 张打印失败（共 %2 张）").arg(i + 1).arg(cnt);
		}
	}

	

	return "";
}



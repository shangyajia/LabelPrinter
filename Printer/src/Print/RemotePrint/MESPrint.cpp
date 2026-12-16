#include "MESPrint.h"
#include "View/WoInputDlg.h"
#include "AppData/AppData.h"
#include "../../PrinterPrivate.h"
#include "Service/LabelPrintRecordService.h"
#include <QMessageBox>
#include <QJsonDocument>
#include <QDebug>
#include "Utils.hpp"
#include "PrintRelation.h"

#pragma execution_character_set("utf-8")

MESPrint::MESPrint(PrinterPrivate* pp)
	:IRemotePrint(pp)
{

}

bool MESPrint::print(const QString& pkgTypeZH, const QString& woId, int batchQty, const QString& prodDate, const QString& inputPn)
{
	QString customId, pol;
	bool bRet = _printerPrv->getCustPolByWo(woId, customId, pol);
	if (!bRet) return false;
	QString errMsg = _printRemote(customId, pol, pkgTypeZH, woId, batchQty, prodDate, inputPn);
	if (errMsg.isEmpty()) return true;

	return false;
}

void MESPrint::print()
{	
	WoInputDlg dlg("", AppData::instance().packageType);
	if (QDialog::Accepted != dlg.exec()) return;

	if (dlg.woId.isEmpty())
	{
		QMessageBox::critical(AppData::instance().mainWidget, "错误", "工单号不能为空！");
		return;
	}

	QString errMsg = _printRemote(AppData::instance().customerId, AppData::instance().pol, dlg.pkgTypeZH, dlg.woId, dlg.batchQty, dlg.prodDate,dlg.inputPn);
	if (!errMsg.isEmpty())
	{
		QMessageBox::critical(AppData::instance().mainWidget, "错误", errMsg);
	}
}


QString MESPrint::_printRemote(const QString& custID, const QString& pol, const QString& pkgTypeZH, const QString& woId, int batchQty, const QString& prodDate,const QString& inputPn)
{
	if (pkgTypeZH != AppData::instance().packageType)
	{
		bool bRet = _printerPrv->openFile(custID, pol, pkgTypeZH);
		if (!bRet) return "打开失败 档案失败！";

		
	}

	// 中文包型 → 英文包型：直接查哈希，不用遍历 keys()（那是 O(n) 的假查找）
	const QString pkgTypeEN = AppData::instance().pkgTypeMapper.value(pkgTypeZH);

	if (pkgTypeEN.isEmpty()) return "未找到对应的包装类型！";

	QString errMsg = _printCreate(woId, pkgTypeEN, batchQty, prodDate,inputPn);

	_printerPrv->_scene->update();

	if (!errMsg.isEmpty()) return errMsg;

	return "";
}

QString MESPrint::_printCreate(const QString& WoId, const QString& PackageType, int batchQty, const QString& prodDate, const QString& inputPn)
{

	QString errMsg;

	QByteArray byteArray = _httpSrv.genLabel(AppData::instance().userID, WoId, PackageType, batchQty, prodDate, inputPn, errMsg);
	if (!errMsg.isEmpty())
	{
		return errMsg;
	}


	return _printByWsRx(WoId, PackageType,QString(byteArray));
}


QString MESPrint::_printByWsRx(const QString& WoId, const QString& PackageType,const QString& rxJson)
{
	// 服务端异常时可能返回 HTML 错误页：不判 parseError 就会得到空对象，
	// type 默认 0 → 被当成"成功"，接着 arr 为空 → 报"查无可打的条码"
	QJsonParseError parseErr;
	const QJsonDocument doc = QJsonDocument::fromJson(rxJson.toUtf8(), &parseErr);
	if (QJsonParseError::NoError != parseErr.error || !doc.isObject())
	{
		return QString("服务端返回内容无法解析：%1").arg(parseErr.errorString());
	}

	const QJsonObject jsonObj = doc.object();

	const int type = jsonObj["type"].toInt(-1);	// 缺字段按失败处理

	if (0 != type)
	{
		const QString msg = jsonObj["message"].toString();
		// message 为空时不能返回空串——上层把空串当成功，会出现"一张没打却提示成功"
		return msg.isEmpty() ? QString("服务端返回失败（type=%1）").arg(type) : msg;
	}

	QJsonArray arr = jsonObj["data"].toArray();

	if (arr.isEmpty())
	{
		return "查无可打的条码！";
	}

	QString lineId;

	LabelPrintRecordService srv;

	QStringList header;
	QString fileName;
	if (AppData::instance().savePrintContent)
	{
		fileName = WoId + "_" + AppData::instance().packageType +"_" + QDateTime::currentDateTime().toString("yyMMddhhmmss") + ".csv";

		fileName = Utils::resourcePath("record/" + fileName);
	}

	QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);

	// 作业名带上 uuid：出纸确认要靠它在打印队列里按 pDocument 找回本批作业
	const QString jobDoc = QString("LabelPrinter_%1").arg(uuid);
	if (auto* printer = _printerPrv->_printerDevice.printer())
	{
		printer->setDocName(jobDoc);
	}

	qInfo("批量打印开始：woID=%s type=%s qty=%d trxGuid=%s 作业=%s",
		  qPrintable(WoId), qPrintable(PackageType), int(arr.size()),
		  qPrintable(uuid), qPrintable(jobDoc));

	// 关联关系在一批标签内不会变，建一次图即可；每张标签只重播种、重新传播
	DepGraph deps;
	deps.build();

	int seq = 0;

	// 整批合成一个打印作业：作业内用 newPage 逐页推进，只在最后走一次纸。
	// 原来每张调用一次 print()（= 一次 StartDoc/EndDoc），POSTEK 驱动在每个作业
	// 结束时都会走纸定位/回退，机械回差逐张累积，就是"越打越偏、最后打在缝隙上"。
	//
	// 作用域不能省：留样和结束标签要另起作业，必须等本作业 painter.end()
	// 之后才能再 begin 同一台 QPrinter，否则第二次 begin 会直接失败。
	{
		PrinterPrivate::PrintJob job(_printerPrv);
		if (!job.isValid())
		{
			return "打印机初始化失败，请检查默认打印机是否为标签打印机";
		}

		for (auto it = arr.begin(); it != arr.end(); ++it)
		{
			++seq;
			QJsonObject obj = it->toObject();
					

			if (1 == seq && jsonObj.contains("PackageType") && jsonObj.contains("CustomerId"))
			{
				QString CustomerId = jsonObj["CustomerId"].toString();
				QString PackageType = jsonObj["PackageType"].toString();

				QString pkgType = AppData::instance().packageType;

				if (CustomerId != AppData::instance().customerId ||
					PackageType != AppData::instance().pkgTypeMapper[pkgType])
				{
					return QString("打印标签与模板不符,请打开%1,%2的模板").arg(CustomerId).arg(PackageType);
					
				}
			}
			QString err;

			for (const auto& item : PrintItem::getPrintItems())
			{
				if (item->updateDataFrmSource(obj, err))
				{
					deps.seed(item->getId());
				}

				// 字段映射不到时不能继续：那样会拿上一张的旧内容打出去，
				// 或者打出缺字段的错标签，还都算成功
				if (!err.isEmpty())
				{
					return QString("第 %1 张标签数据映射失败：%2").arg(seq).arg(err);
				}
			}

			deps.propagate();

			if (obj.contains("LineId"))
			{
				lineId = obj["LineId"].toString();
			}

			LabelPrintRecord record;
			record.woID = std::string(WoId.toUtf8());
			record.customerCode = std::string(AppData::instance().customerId.toUtf8());
			record.pol = std::string(AppData::instance().pol.toUtf8());
			record.labelType = std::string(PackageType.toUtf8());

			QJsonDocument doc(obj);
			QString strObj = doc.toJson(QJsonDocument::Compact);
			record.label = std::string(strObj.toUtf8());
			record.trxGuid = std::string(uuid.toUtf8());

			// 记录落库失败 = 这批标签不能补打，必须让操作员知道，不能静默忽略。
			// 注意语义是"已提交打印"：此刻作业还在 spooler 里，是否真的出纸由下面 confirmJob 判定
			if (!srv.insPrintRecord(record))
			{
				return QString("第 %1 张标签已提交打印，但打印记录保存失败（无法补打），请检查服务端").arg(seq);
			}

			if (!job.printPage())
			{
				return QString("打印机打印失败，第 %1 张").arg(seq);
			}

			if (AppData::instance().savePrintContent)
			{
				_savePrintContent(fileName, header);
			}
		}
	}

	// 出纸确认：上面只是把作业交给 spooler，真正出没出纸要看打印队列。
	// 卡纸/缺纸/脱机/作业被删都在这里兜住，避免"提示成功但一张没打"。
#ifndef DEBUG
	{
		int pages = 0;
		QString detail;
		const auto confirm = _printerPrv->_printerDevice.confirmJob(jobDoc, 5000, pages, detail);

		switch (confirm)
		{
		case PrinterDevice::PrintConfirm::Printed:
			qInfo("出纸确认：作业 %s 已打印完成（%d 张）", qPrintable(jobDoc), pages);
			break;

		case PrinterDevice::PrintConfirm::StillPrinting:
			qInfo("出纸确认：作业 %s 仍在打印队列中（已出 %d 张，共 %d 张）",
				  qPrintable(jobDoc), pages, seq);
			break;

		case PrinterDevice::PrintConfirm::NotQueued:
			qWarning("出纸确认：作业 %s 未在打印队列中找到——%s", qPrintable(jobDoc), qPrintable(detail));
			break;

		case PrinterDevice::PrintConfirm::NoPrinter:
			qCritical("出纸确认：%s", qPrintable(detail));
			return QString("已提交 %1 张标签，但无法确认打印结果：%2").arg(seq).arg(detail);

		case PrinterDevice::PrintConfirm::Failed:
			qCritical("出纸确认：作业 %s 打印失败（已出 %d 张）——%s",
					  qPrintable(jobDoc), pages, qPrintable(detail));
			return QString("已提交 %1 张标签，打印机报告异常：%2（作业 %3）")
				.arg(seq).arg(detail).arg(jobDoc);
		}
	}
	qInfo("批量打印结束：woID=%s 共 %d 张，作业=%s", qPrintable(WoId), seq, qPrintable(jobDoc));
#else
	qInfo("调试构建：已导出 %d 张 PNG，未驱动打印机（作业=%s）", seq, qPrintable(jobDoc));
#endif

	//打印留样
	if (AppData::instance().printSample)
	{
		_printerPrv->print();
	}



	if (AppData::instance().printEmptyPage)
	{
		// 英文包型 → 中文包型（反向查一次即可，不再手写遍历）
		const QString pkgZH = AppData::instance().pkgTypeMapper.key(PackageType);
		_printerPrv->printEndLabel(lineId, pkgZH, WoId);
	}

	return "";
}

void MESPrint::_savePrintContent(const QString& fileName, QStringList& header)
{
	bool bWriteHeader = header.isEmpty();
	QStringList content;

	for (const auto& printItem : PrintItem::getPrintItems())
	{
		PrintItemData* pItemData = printItem->getPrintItemData();
		for (const auto& sub : pItemData->subStr)
		{
			if ("固定" != sub.dataSource.sourceCate)
			{
				if (bWriteHeader)
				{
					header << sub.dataSource.sourceCate;
				}
				content << sub.content;
			}
		}
	}
	QFile file(fileName);
	if (file.open(QIODevice::OpenModeFlag::WriteOnly | QIODevice::OpenModeFlag::Append))
	{
		if (bWriteHeader)
		{
			file.write(header.join(",").toUtf8());
			file.write("\r\n");
		}
		file.write(content.join(",").toUtf8());
		file.write("\r\n");
	}
}
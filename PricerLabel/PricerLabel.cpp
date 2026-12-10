#include "PricerLabel.h"
#include <QMessageBox>
#include <QJsonDocument>
#include "dbng.hpp"
#include "mysql.hpp"
#include <QJsonObject>
#include <QJsonArray>
#include "Config\Config.h"

using namespace ormpp;

#pragma execution_character_set("utf-8")

struct LabelMESTrx
{
	std::string woId = "W1";
	std::string customerCode = "C1";
	std::string pol = "P1";
	std::string packageType;
	std::string rxRaw = "";
};

REFLECTION_WITH_NAME(LabelMESTrx, "label_mes_trx",
	woId,
	customerCode,
	pol,
	packageType,
	rxRaw
)

PricerLabel::PricerLabel(QWidget* parent)
	: QMainWindow(parent)
{
	ui.setupUi(this);

	ui.cmb_pkgType->addItems(QStringList() << "大箱" << "小箱" << "卷盤");
}

PricerLabel::~PricerLabel()
{
}

void PricerLabel::on_btn_ok_clicked()
{
	QString strSN = ui.lineEdit_sn->text();
	int qty = ui.lineEdit_qty->text().toInt();
	QString pkgType = ui.cmb_pkgType->currentText();

	QString checkSN;

	QJsonObject jsonObj;
	jsonObj["Type"] = 0;
	jsonObj["Message"] = "OK";

	QJsonArray jsonArray;

	for (int i = 0; i < qty; i++)
	{
		checkSN = getCheckSN(strSN);

		QJsonObject obj;
		obj["Sn"] = checkSN;
		obj["TrxGuid"] = checkSN;
		obj["WoId"] = "W1";
		jsonArray.append(obj);
		strSN = strAutoIncrement(strSN);
	}

	jsonObj["Data"] = jsonArray;

	QJsonDocument doc(jsonObj);
	QString jsonStr = doc.toJson(QJsonDocument::Compact);
	if ("大箱" == pkgType)
	{
		pkgType = "LargeBox";
	}
	else if ("小箱" == pkgType)
	{
		pkgType = "SmallBox";
	}
	else if ("卷盤" == pkgType)
	{
		pkgType = "Reel";
	}

	save2DB(jsonStr, pkgType);

	QMessageBox::information(this, "提示", "完成！");
}

QString PricerLabel::getCheckSN(const QString& sn)
{
	QByteArray byteArr = sn.toUtf8();
	quint64 sum = 0;
	int checkNum = 0;
	for (int i = 0, length = byteArr.size(); i < length; i++)
	{
		sum += byteArr.at(i);
	}
	checkNum = sum % 10;
	return QString("%1%2").arg(sn).arg(checkNum);
}

QString PricerLabel::strAutoIncrement(const QString& sn)
{
	QString result = sn;
	int i = result.size() - 1;
	int carry = 1; // 要加1

	while (i >= 0 && carry > 0)
	{
		int digit = result[i].digitValue();
		digit += carry;
		if (digit == 10)
		{
			digit = 0;
			carry = 1;
		}
		else
		{
			carry = 0;
		}
		result[i] = QChar('0' + digit);
		i--;
	}
	// 最高位产生进位，例如 "999" → "1000"
	if (carry > 0)
	{
		result.prepend('1');
	}
	return result;
}

void PricerLabel::save2DB(const QString& rxRaw, const QString& pkgType)
{
	dbng<mysql> mysql;
	mysql.connect(Config::dbIP.c_str(), Config::dbUser, Config::dbPwd, Config::dbName, Config::timeout, Config::port);
	mysql.execute("delete from label_mes_trx where woId = ? and packageType = ?", "W1", std::string(pkgType.toUtf8()));

	LabelMESTrx trx;
	trx.packageType = std::string(pkgType.toUtf8());
	trx.rxRaw = std::string(rxRaw.toUtf8());
	mysql.insert(trx);
}
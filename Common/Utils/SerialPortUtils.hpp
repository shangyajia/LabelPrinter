#pragma once
#include <QtSerialPort/QSerialPort>
#include <QtSerialPort/QSerialPortInfo>

class SerialPortUtils
{
public:
	static QStringList serialPortList()
	{
		QStringList serialPortList;
		foreach (const QSerialPortInfo& portInfo, QSerialPortInfo::availablePorts())
		{
			serialPortList.append(portInfo.portName());
		}
		return serialPortList;
	}
	static QStringList BaudRateList()
	{
		return QStringList() << "1200" << "2400" << "4800" << "9600" << "19200" << "38400" << "57600" << "115200";
	}
	static QString BaudRate2Str(QSerialPort::BaudRate baudRate)
	{
		switch (baudRate)
		{
		case QSerialPort::Baud1200:
			return "1200";
		case QSerialPort::Baud2400:
			return "2400";
		case QSerialPort::Baud4800:
			return "4800";
		case QSerialPort::Baud9600:
			return "9600";
		case QSerialPort::Baud19200:
			return "19200";
		case QSerialPort::Baud38400:
			return "38400";
		case QSerialPort::Baud57600:
			return "57600";
		case QSerialPort::Baud115200:
			return "115200";
		default:
			break;
		}
		return "Unknown";
	}

	static QSerialPort::BaudRate Str2BaudRate(const QString& baudRate)
	{
		bool bOK = false;
		int nBaudRate = baudRate.toInt(&bOK);
		if (!bOK)
			return static_cast<QSerialPort::BaudRate>(-1);

		return static_cast<QSerialPort::BaudRate>(nBaudRate);
	}

	static QStringList DataBitsList() { return QStringList() << "5" << "6" << "7" << "8"; }

	static QString DataBits2Str(QSerialPort::DataBits dataBits)
	{
		switch (dataBits)
		{
		case QSerialPort::Data5:
			return "5";
		case QSerialPort::Data6:
			return "6";
		case QSerialPort::Data7:
			return "7";
		case QSerialPort::Data8:
			return "8";
		default:
			break;
		}
		return "Unknown";
	}

	static QSerialPort::DataBits Str2DataBits(const QString& dataBits)
	{
		bool bOK = false;
		int nDataBits = dataBits.toInt(&bOK);
		if (!bOK)
			return static_cast<QSerialPort::DataBits>(-1);

		return static_cast<QSerialPort::DataBits>(nDataBits);
	}

	static QStringList ParityList() { return QStringList() << "None" << "Even" << "Odd" << "Space" << "Mark"; }

	static QString Parity2Str(QSerialPort::Parity parity)
	{
		switch (parity)
		{
		case QSerialPort::NoParity:
			return "None";
		case QSerialPort::EvenParity:
			return "Even";
		case QSerialPort::OddParity:
			return "Odd";
		case QSerialPort::SpaceParity:
			return "Space";
		case QSerialPort::MarkParity:
			return "Mark";
		default:
			break;
		}
		return "Unknown";
	}

	static QSerialPort::Parity Str2Parity(const QString& parity)
	{

		if ("None" == parity)
			return QSerialPort::NoParity;
		if ("Even" == parity)
			return QSerialPort::EvenParity;
		if ("Odd" == parity)
			return QSerialPort::OddParity;
		if ("Space" == parity)
			return QSerialPort::SpaceParity;
		if ("Mark" == parity)
			return QSerialPort::MarkParity;
		return static_cast<QSerialPort::Parity>(-1);
		;
	}

	static QStringList StopBitsList() { return QStringList() << "1" << "1.5" << "2"; }

	static QString StopBits2Str(QSerialPort::StopBits stopBits)
	{
		switch (stopBits)
		{
		case QSerialPort::OneStop:
			return "1";
		case QSerialPort::OneAndHalfStop:
			return "1.5";
		case QSerialPort::TwoStop:
			return "2";
		default:
			break;
		}
		return "Unknown";
	}

	static QSerialPort::StopBits Str2StopBits(const QString& stopBits)
	{

		if ("1" == stopBits)
			return QSerialPort::OneStop;
		if ("1.5" == stopBits)
			return QSerialPort::OneAndHalfStop;
		if ("2" == stopBits)
			return QSerialPort::TwoStop;
		return static_cast<QSerialPort::StopBits>(-1);
	}
};

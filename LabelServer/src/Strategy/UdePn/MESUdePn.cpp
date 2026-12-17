#include "MESUdePn.h"
#include <stdexcept>

std::string MESUdePn::gen(GenLabelData* pGenData)
{
	ensureGenLabelData(pGenData);
	QString dateCode = QString::fromStdString(pGenData->DateCode);
	QString udePn = QString::fromStdString(pGenData->UdePn);
	if (dateCode.isEmpty() || udePn.isEmpty())
	{
		throw std::runtime_error("DateCode为空或UdePn为空");
	}

	// DateCode 最后一个字母是大写料号从最后的-截掉
	// RU1-161A9R1F-F => RU1-161A9R1F
	QChar lastLetter = dateCode.back();
	if (lastLetter.isUpper())
	{
		int idx = udePn.lastIndexOf("-");
		if (idx != -1)
		{
			udePn = udePn.left(idx);
		}
	}
	return udePn.toStdString();
}
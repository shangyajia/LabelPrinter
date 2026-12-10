#include "PrintLogModel.h"

#include <algorithm>
#include <QColor>
#include <QFont>
#include <QJsonObject>

#include "AppData/AppData.h"

#pragma execution_character_set("utf-8")

PrintLogModel::PrintLogModel(QObject* parent)
	: QAbstractItemModel(parent)
{
}

PrintLogModel::~PrintLogModel()
{
}

//设置标题
void PrintLogModel::setHeaderList(const QStringList& lst)
{
	// 列数会随查询字段变化：必须先清空，否则每次查询都往后面追加一遍，
	// 表头越翻越宽、data() 里的列下标与实际数据整体错位
	beginResetModel();
	headerList.clear();
	headerList << "序号" << lst;
	endResetModel();
}

void PrintLogModel::setData(const QJsonArray& jsonArr) //设置数据
{
	beginResetModel();
	_data = jsonArr;
	endResetModel();
}

Qt::ItemFlags  PrintLogModel::flags(const QModelIndex& index) const
{
	return QAbstractItemModel::flags(index) & ~Qt::ItemIsEditable;
}

QModelIndex PrintLogModel::index(int row, int column, const QModelIndex& parent) const
{
	return hasIndex(row, column, parent) ? createIndex(row, column) : QModelIndex();
}

QModelIndex PrintLogModel::parent(const QModelIndex& child) const
{
	return QModelIndex();
}

int PrintLogModel::rowCount(const QModelIndex& parent) const
{
	return _data.size();
}

int PrintLogModel::columnCount(const QModelIndex& parent) const
{
	return headerList.size();
}

QVariant PrintLogModel::data(const QModelIndex& index, int role) const
{
	if (!index.isValid())
	{
		return QVariant();
	}

	int row = index.row();
	int col = index.column();

	if (row < 0 || row >= _data.size() || col < 0 || col >= headerList.size())
		return QVariant();

	role = role == Qt::EditRole ? Qt::DisplayRole : role;
	if (Qt::DisplayRole == role)
	{
		if (col == 0)
		{
			return row + 1;
		}
		QString key = headerList.at(col);
		QJsonValue val = _data.at(row).toObject().value(key);
		return val.toString();
	}
	else if (role == Qt::TextAlignmentRole)
	{
		return Qt::AlignCenter;
	}

	return QVariant();
}

QVariant PrintLogModel::headerData(int section, Qt::Orientation orientation, int role) const
{
	if (role != Qt::DisplayRole)
	{
		return QVariant();
	}
	if (orientation == Qt::Horizontal)
	{
		if (section >= 0 && section < headerList.size())
		{
			QString header = headerList.at(section);
			if (AppData::instance().labelFieldENMapper.contains(header))
			{
				return QString::fromUtf8(AppData::instance().labelFieldENMapper[header].fieldZH.c_str());
			}
			return header;
		}
	}
	return QVariant();
}

QString PrintLogModel::getTrxGuid(int row)
{
	if (row < 0 || row >= _data.size()) return {};
	return _data.at(row).toObject().value("TrxGuid").toString();
}

QString PrintLogModel::getId(int row)
{
	if (row < 0 || row >= _data.size()) return {};
	return _data.at(row).toObject().value("Id").toString();
}

QString PrintLogModel::getCustomerId(int row)
{
	if (row < 0 || row >= _data.size()) return {};
	return _data.at(row).toObject().value("CustomerId").toString();
}

QString PrintLogModel::getPol(int row)
{
	if (row < 0 || row >= _data.size()) return {};
	return _data.at(row).toObject().value("ShipTo").toString();
}

QString PrintLogModel::getPkgType(int row)
{
	if (row < 0 || row >= _data.size()) return {};
	return _data.at(row).toObject().value("PackageType").toString();
}

void PrintLogModel::update()
{
	emit layoutChanged();
}
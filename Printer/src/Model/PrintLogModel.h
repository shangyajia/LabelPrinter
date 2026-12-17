#pragma once
#include <vector>

#include <QAbstractItemModel>
#include <QJsonArray.h>

class PrintLogModel : public QAbstractItemModel
{
	Q_OBJECT

public:
	explicit PrintLogModel(QObject* parent = 0);

	~PrintLogModel();

	void setHeaderList(const QStringList&); // 设置标题

	void setData(const QJsonArray& jsonArr); // 设置数据

	Qt::ItemFlags flags(const QModelIndex& index) const override; // 设置可编辑

	QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;

	QModelIndex parent(const QModelIndex& child) const override;

	int rowCount(const QModelIndex& parent = QModelIndex()) const override;

	int columnCount(const QModelIndex& parent = QModelIndex()) const override;

	QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

	QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

	QString getTrxGuid(int row);
	QString getId(int row);
	QString getCustomerId(int row);
	QString getPol(int row);
	QString getPkgType(int row);

	void update();

private:
	QStringList headerList;
	QJsonArray _data;
};

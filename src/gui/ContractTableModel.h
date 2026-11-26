#pragma once
#include <QAbstractTableModel>
#include "core/Contract.h"
#include "core/Repository.h"

class ContractTableModel : public QAbstractTableModel {
    Q_OBJECT
    const Repository<Contract>& repo_;
public:
    explicit ContractTableModel(const Repository<Contract>& repo, QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    void refresh();
};

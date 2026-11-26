#include "ContractTableModel.h"

ContractTableModel::ContractTableModel(const Repository<Contract>& repo, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo) {}

int ContractTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(repo_.size());
}

int ContractTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : 7;
}

QVariant ContractTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return {};
    if (index.row() < 0 || index.row() >= static_cast<int>(repo_.size())) return {};
    const Contract& c = *repo_.getAll()[index.row()];
    switch (index.column()) {
        case 0: return c.getId();
        case 1: return QString::fromStdString(c.getAuthor()->getFullName());
        case 2: return QString::fromStdString(c.getPublication()->getTitle());
        case 3: return QString::number(c.getRoyaltyPercent(), 'f', 1) + " %";
        case 4: return QString::fromStdString(c.getSignDate());
        case 5: return QString::fromStdString(c.getExpiryDate());
        case 6: return QString::fromUtf8(toString(c.getStatus()));
    }
    return {};
}

QVariant ContractTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    static const char* headers[] = {"№", "Автор", "Издание", "Роялти",
                                    "Подписан", "Действует до", "Статус"};
    return (section >= 0 && section < 7) ? QString::fromUtf8(headers[section]) : QVariant();
}

void ContractTableModel::refresh() {
    beginResetModel();
    endResetModel();
}

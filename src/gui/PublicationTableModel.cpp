#include "PublicationTableModel.h"
#include "core/Exceptions.h"

PublicationTableModel::PublicationTableModel(const Repository<Publication>& repo,
                                             const Repository<Author>& authors, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), authors_(authors), visible_(repo.getAll()) {}

int PublicationTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int PublicationTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : 8;
}

QVariant PublicationTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return {};
    if (index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const Publication& p = *visible_[index.row()];
    switch (index.column()) {
        case 0: return p.getId();
        case 1: return p.typeName() == "PrintBook" ? QString("Печатная") : QString("Электронная");
        case 2: return QString::fromStdString(p.getTitle());
        case 3: return QString::fromStdString(p.getGenre());
        case 4: return p.getYear();
        case 5:
            try {
                return QString::fromStdString(authors_.findById(p.getAuthorId())->getFullName());
            } catch (const ObjectNotFoundException&) {
                return QString("—");
            }
        case 6: return QString::number(p.calculateCost(), 'f', 2);
        case 7: return p.productionDays();
    }
    return {};
}

QVariant PublicationTableModel::headerData(int section, Qt::Orientation orientation,
                                           int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    static const char* headers[] = {"ID", "Тип", "Название", "Жанр", "Год",
                                    "Автор", "Себестоимость, BYN", "Срок, дн."};
    return (section >= 0 && section < 8) ? QString::fromUtf8(headers[section]) : QVariant();
}

void PublicationTableModel::refresh() {
    beginResetModel();
    visible_ = repo_.getAll();
    endResetModel();
}

void PublicationTableModel::showOnly(const std::vector<PublicationPtr>& items) {
    beginResetModel();
    visible_ = items;
    endResetModel();
}

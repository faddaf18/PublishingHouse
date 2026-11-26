#include "AuthorTableModel.h"

AuthorTableModel::AuthorTableModel(const Repository<Author>& repo, QObject* parent)
    : QAbstractTableModel(parent), repo_(repo), visible_(repo.getAll()) {}

int AuthorTableModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(visible_.size());
}

int AuthorTableModel::columnCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : 6;
}

QVariant AuthorTableModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return {};
    if (index.row() < 0 || index.row() >= static_cast<int>(visible_.size())) return {};
    const Author& a = *visible_[index.row()];
    switch (index.column()) {
        case 0: return a.getId();
        case 1: return QString::fromStdString(a.getLastName());
        case 2: return QString::fromStdString(a.getFirstName());
        case 3: return QString::fromStdString(a.getMiddleName());
        case 4: return QString::fromStdString(a.getEmail());
        case 5: return QString::fromStdString(a.getPhone());
    }
    return {};
}

QVariant AuthorTableModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (role != Qt::DisplayRole || orientation != Qt::Horizontal) return {};
    static const char* headers[] = {"ID", "Фамилия", "Имя", "Отчество", "Email", "Телефон"};
    return (section >= 0 && section < 6) ? QString::fromUtf8(headers[section]) : QVariant();
}

void AuthorTableModel::refresh() {
    beginResetModel();
    visible_ = repo_.getAll();
    endResetModel();
}

void AuthorTableModel::showOnly(const std::vector<AuthorPtr>& items) {
    beginResetModel();
    visible_ = items;
    endResetModel();
}

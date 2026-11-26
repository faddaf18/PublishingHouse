#pragma once
#include <QDialog>
#include "core/Author.h"
#include "core/Publication.h"
#include "core/Repository.h"

class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLineEdit;
class QSpinBox;

class PublicationDialog : public QDialog {
    Q_OBJECT
    QFormLayout* form_;
    QComboBox* typeBox_;
    QLineEdit* titleEdit_;
    QLineEdit* genreEdit_;
    QSpinBox* yearSpin_;
    QComboBox* authorBox_;
    // поля печатной книги
    QSpinBox* pagesSpin_;
    QComboBox* coverBox_;
    QSpinBox* printRunSpin_;
    // поля электронной книги
    QDoubleSpinBox* fileSizeSpin_;
    QComboBox* formatBox_;

    void setRowVisible(QWidget* field, bool visible);
    void updateTypeFields();
    void validate();   // бросает InvalidInputException
public:
    PublicationDialog(const Repository<Author>& authors, QWidget* parent = nullptr);
    PublicationPtr getPublication() const;   // id = 0, настоящий id выдаёт PublishingHouse
    void accept() override;
};

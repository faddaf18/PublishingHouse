#pragma once
#include <QDialog>
#include "core/Author.h"

class QLineEdit;

class AuthorDialog : public QDialog {
    Q_OBJECT
    QLineEdit* lastNameEdit_;
    QLineEdit* firstNameEdit_;
    QLineEdit* middleNameEdit_;
    QLineEdit* emailEdit_;
    QLineEdit* phoneEdit_;
    void validate();   // бросает InvalidInputException
public:
    explicit AuthorDialog(QWidget* parent = nullptr);
    Author getAuthor() const;   // id = 0, настоящий id выдаёт PublishingHouse
    void accept() override;
};

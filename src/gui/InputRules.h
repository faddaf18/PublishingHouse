#pragma once
// Правила ввода для полей: недопустимые символы просто не набираются с клавиатуры
// (и не вставляются из буфера). Итоговая проверка выполняется при нажатии «ОК».
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QString>

namespace InputRules {

inline void applyPattern(QLineEdit* edit, const char* pattern, int maxLength) {
    edit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QString::fromUtf8(pattern)), edit));
    edit->setMaxLength(maxLength);
}

// Фамилия, имя, отчество, жанр: русские и латинские буквы, пробел, дефис, апостроф
inline void nameField(QLineEdit* edit, int maxLength = 40) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё\-' ]*)re", maxLength);
}

// Название издания: буквы, цифры, пробел и основные знаки препинания
inline void titleField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-zА-Яа-яЁё0-9 .,:;!?'"«»()+#&/–—\-]*)re", 150);
}

inline void emailField(QLineEdit* edit) {
    applyPattern(edit, R"re([A-Za-z0-9._%+@\-]*)re", 50);
}

inline void phoneField(QLineEdit* edit) {
    applyPattern(edit, R"re([0-9+()\- ]*)re", 20);
}

inline bool isValidEmail(const QString& s) {
    static const QRegularExpression re(R"re(^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$)re");
    return re.match(s).hasMatch();
}

// «+» только в начале, всего от 7 до 15 цифр
inline bool isValidPhone(const QString& s) {
    static const QRegularExpression re(R"re(^\+?[0-9][0-9()\- ]*$)re");
    if (!re.match(s).hasMatch()) return false;
    int digits = 0;
    for (QChar c : s)
        if (c.isDigit()) ++digits;
    return digits >= 7 && digits <= 15;
}

// В названии должна быть хотя бы одна буква или цифра
inline bool isValidTitle(const QString& s) {
    for (QChar c : s)
        if (c.isLetterOrNumber()) return true;
    return false;
}

} // namespace InputRules

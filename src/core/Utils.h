#pragma once
// Небольшие вспомогательные функции (без Qt)
#include <cstddef>
#include <ctime>
#include <string>

namespace util {

// Текущая дата в формате yyyy-MM-dd (строки в таком формате сравниваются как даты)
inline std::string todayIso() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tm);
    return buf;
}

// Приведение UTF-8 строки к нижнему регистру (латиница и кириллица),
// чтобы поиск по названию не зависел от регистра.
inline std::string toLowerUtf8(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : static_cast<char>(c);
            ++i;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
            unsigned cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            if (cp >= 0x0410 && cp <= 0x042F) cp += 0x20;        // А-Я -> а-я
            else if (cp >= 0x0400 && cp <= 0x040F) cp += 0x50;   // Ё и др.
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
            i += 2;
        } else {
            out += s[i];
            ++i;
        }
    }
    return out;
}


// Допустимое имя/фамилия/отчество/жанр: только буквы (латиница и кириллица), пробел,
// дефис и апостроф. Разделитель обязан стоять между буквами (не в начале, не в конце,
// не два подряд). Длина — до maxLen символов.
inline bool isValidName(const std::string& s, std::size_t maxLen = 40) {
    if (s.empty()) return false;
    bool prevLetter = false;
    std::size_t count = 0;
    for (std::size_t i = 0; i < s.size();) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        unsigned cp;
        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size() &&
                   (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            i += 2;
        } else {
            return false;   // любые другие символы недопустимы
        }
        ++count;
        const bool letter = (cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
                            (cp >= 0x0400 && cp <= 0x04FF);
        if (letter) {
            prevLetter = true;
        } else if (cp == ' ' || cp == '-' || cp == '\'') {
            if (!prevLetter) return false;
            prevLetter = false;
        } else {
            return false;
        }
    }
    return prevLetter && count <= maxLen;
}

// Название издания: не пусто, не длиннее maxLen байт, без управляющих символов
inline bool isValidTitle(const std::string& s, std::size_t maxLen = 300) {
    if (s.empty() || s.size() > maxLen) return false;
    for (unsigned char c : s)
        if (c < 0x20 || c == 0x7F) return false;
    return true;
}

} // namespace util

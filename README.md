# Книжное издательство (Qt)

Курсовая работа: учёт авторов, изданий (печатных и электронных) и авторских договоров.

## Структура
- `src/core/` — предметная область без Qt: Author, Publication (абстрактный), PrintBook, EBook,
  Contract, Repository<T>, PublishingHouse, FileStorage, система исключений.
- `src/gui/` — Qt: MainWindow, три табличные модели (QAbstractTableModel), три диалога (QDialog).
- `src/main.cpp` — точка входа.

## Сборка
Нужны Qt 5.15+ или Qt 6 и компилятор с C++20 (GCC 10+, MSVC 2019 16.11+).

**Qt Creator:** File → Open File or Project → `CMakeLists.txt` (или `PublishingHouse.pro`) → Run.

**Консоль:**
    cmake -B build
    cmake --build build

## Данные
Кнопки «Сохранить»/«Загрузить» (меню «Файл», Ctrl+S / Ctrl+O) работают с папкой `data`
рядом с исполняемым файлом: `authors.txt`, `publications.txt`, `contracts.txt`.
Если папка уже есть, данные подгружаются при запуске.

## SonarQube
Ссылка на [SonarCloud проекта](https://sonarcloud.io/project/configuration?id=faddaf18_PublishingHouse)

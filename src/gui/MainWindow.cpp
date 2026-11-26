#include "MainWindow.h"
#include <QAction>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTableView>
#include <QVBoxLayout>
#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>
#include "AuthorDialog.h"
#include "AuthorTableModel.h"
#include "ContractDialog.h"
#include "ContractTableModel.h"
#include "InputRules.h"
#include "PublicationDialog.h"
#include "PublicationTableModel.h"

namespace {
const ContractStatus kStatuses[] = {ContractStatus::Draft, ContractStatus::Signed,
                                    ContractStatus::Active, ContractStatus::Expired,
                                    ContractStatus::Terminated};

struct SortItem {
    const char* title;
    int key;
};

// Заполняет пару списков: «по чему сортировать» и «в каком порядке»
void fillSortBoxes(QComboBox* keyBox, QComboBox* orderBox, std::initializer_list<SortItem> items) {
    for (const SortItem& it : items) keyBox->addItem(QString::fromUtf8(it.title), it.key);
    orderBox->addItem("По возрастанию");
    orderBox->addItem("По убыванию");
}
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      house_(std::make_unique<PublishingHouse>()),
      storage_(std::make_unique<FileStorage>(
          (QCoreApplication::applicationDirPath() + "/data").toStdString())) {
    authorModel_ = new AuthorTableModel(house_->authors(), this);
    publicationModel_ = new PublicationTableModel(house_->publications(), house_->authors(), this);
    contractModel_ = new ContractTableModel(house_->contracts(), this);

    buildUi();

    // Если данные уже сохранялись, подгружаем их; иначе показываем примеры
    if (QDir(QString::fromStdString(storage_->dataDir())).exists()) {
        try {
            house_->loadAll(*storage_);
        } catch (const PublishingException& e) {
            QMessageBox::warning(
                this, "Ошибка загрузки",
                QString::fromStdString(e.what()) +
                    "\n\nБудут показаны примеры данных. Если файлы сохранены старой версией "
                    "программы, удалите папку data рядом с программой.");
            house_->loadSampleData();
        }
    } else {
        house_->loadSampleData();
    }
    refreshAll();
}

MainWindow::~MainWindow() = default;

QTableView* MainWindow::createView(QAbstractItemModel* model) {
    auto* view = new QTableView;
    view->setModel(model);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setAlternatingRowColors(true);
    view->verticalHeader()->setVisible(false);
    view->horizontalHeader()->setStretchLastSection(true);
    view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    view->horizontalHeader()->setStretchLastSection(true);
    return view;
}

void MainWindow::buildUi() {
    setWindowTitle("Книжное издательство");
    resize(1100, 620);

    // --- меню ---
    auto* saveAct = new QAction("Сохранить", this);
    saveAct->setShortcut(QKeySequence::Save);
    connect(saveAct, &QAction::triggered, this, &MainWindow::onSave);
    auto* loadAct = new QAction("Загрузить", this);
    loadAct->setShortcut(QKeySequence::Open);
    connect(loadAct, &QAction::triggered, this, &MainWindow::onLoad);
    auto* samplesAct = new QAction("Загрузить примеры данных", this);
    connect(samplesAct, &QAction::triggered, this, &MainWindow::onLoadSamples);
    auto* exitAct = new QAction("Выход", this);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);
    QMenu* fileMenu = menuBar()->addMenu("Файл");
    fileMenu->addAction(saveAct);
    fileMenu->addAction(loadAct);
    fileMenu->addAction(samplesAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);

    auto* tabs = new QTabWidget;

    // --- вкладка «Авторы» (с поиском по ФИО) ---
    authorView_ = createView(authorModel_);
    authorSearchEdit_ = new QLineEdit;
    authorSearchEdit_->setPlaceholderText("Поиск по ФИО (слова можно вводить в любом порядке)…");
    authorSearchEdit_->setClearButtonEnabled(true);
    InputRules::nameField(authorSearchEdit_, 100);
    connect(authorSearchEdit_, &QLineEdit::textChanged, this, &MainWindow::onSearchAuthors);

    auto* addAuthorBtn = new QPushButton("Добавить автора");
    connect(addAuthorBtn, &QPushButton::clicked, this, &MainWindow::onAddAuthor);

    auto* authorTab = new QWidget;
    auto* authorLayout = new QVBoxLayout(authorTab);
    auto* authorSearchRow = new QHBoxLayout;
    authorSearchRow->addWidget(new QLabel("Поиск:"));
    authorSearchRow->addWidget(authorSearchEdit_, 1);
    authorLayout->addLayout(authorSearchRow);
    authorLayout->addWidget(authorView_);
    auto* authorButtons = new QHBoxLayout;
    authorButtons->addWidget(addAuthorBtn);
    authorButtons->addStretch();
    authorLayout->addLayout(authorButtons);
    tabs->addTab(authorTab, "Авторы");

    // --- вкладка «Издания» ---
    publicationView_ = createView(publicationModel_);
    searchEdit_ = new QLineEdit;
    searchEdit_->setPlaceholderText("Поиск по названию…");
    searchEdit_->setClearButtonEnabled(true);
    genreBox_ = new QComboBox;
    refreshGenres();

    pubSortBox_ = new QComboBox;
    pubOrderBox_ = new QComboBox;
    fillSortBoxes(pubSortBox_, pubOrderBox_,
                  {{"По номеру (ID)", static_cast<int>(PublicationSortKey::Id)},
                   {"По названию", static_cast<int>(PublicationSortKey::Title)},
                   {"По автору", static_cast<int>(PublicationSortKey::Author)},
                   {"По жанру", static_cast<int>(PublicationSortKey::Genre)},
                   {"По году издания", static_cast<int>(PublicationSortKey::Year)},
                   {"По типу издания", static_cast<int>(PublicationSortKey::Type)},
                   {"По себестоимости", static_cast<int>(PublicationSortKey::Cost)},
                   {"По сроку производства", static_cast<int>(PublicationSortKey::Days)}});

    connect(searchEdit_, &QLineEdit::textChanged, this, &MainWindow::onSearch);
    connect(genreBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onFilterByGenre(); });
    connect(pubSortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onSortPublications(); });
    connect(pubOrderBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onSortPublications(); });

    auto* addPubBtn = new QPushButton("Добавить издание");
    auto* removePubBtn = new QPushButton("Удалить издание");
    connect(addPubBtn, &QPushButton::clicked, this, &MainWindow::onAddPublication);
    connect(removePubBtn, &QPushButton::clicked, this, &MainWindow::onRemovePublication);

    auto* pubTab = new QWidget;
    auto* pubLayout = new QVBoxLayout(pubTab);
    auto* filterRow = new QHBoxLayout;
    filterRow->addWidget(new QLabel("Поиск:"));
    filterRow->addWidget(searchEdit_, 1);
    filterRow->addWidget(new QLabel("Жанр:"));
    filterRow->addWidget(genreBox_);
    pubLayout->addLayout(filterRow);
    auto* pubSortRow = new QHBoxLayout;
    pubSortRow->addWidget(new QLabel("Сортировка:"));
    pubSortRow->addWidget(pubSortBox_);
    pubSortRow->addWidget(pubOrderBox_);
    pubSortRow->addStretch();
    pubLayout->addLayout(pubSortRow);
    pubLayout->addWidget(publicationView_);
    auto* pubButtons = new QHBoxLayout;
    pubButtons->addWidget(addPubBtn);
    pubButtons->addWidget(removePubBtn);
    pubButtons->addStretch();
    pubLayout->addLayout(pubButtons);
    tabs->addTab(pubTab, "Издания");

    // --- вкладка «Договоры» ---
    contractView_ = createView(contractModel_);
    contractSortBox_ = new QComboBox;
    contractOrderBox_ = new QComboBox;
    fillSortBoxes(contractSortBox_, contractOrderBox_,
                  {{"По номеру договора", static_cast<int>(ContractSortKey::Id)},
                   {"По автору", static_cast<int>(ContractSortKey::AuthorName)},
                   {"По изданию", static_cast<int>(ContractSortKey::PublicationTitle)},
                   {"По роялти", static_cast<int>(ContractSortKey::Royalty)},
                   {"По дате подписания", static_cast<int>(ContractSortKey::SignDate)},
                   {"По сроку действия", static_cast<int>(ContractSortKey::ExpiryDate)},
                   {"По статусу", static_cast<int>(ContractSortKey::Status)}});
    connect(contractSortBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onSortContracts(); });
    connect(contractOrderBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { onSortContracts(); });
    connect(contractView_, &QTableView::doubleClicked, this,
            [this](const QModelIndex&) { onEditContract(); });   // двойной клик = изменить

    auto* signBtn = new QPushButton("Заключить договор");
    auto* editBtn = new QPushButton("Изменить условия");
    auto* removeBtn = new QPushButton("Удалить договор");
    auto* statusBtn = new QPushButton("Изменить статус");
    auto* royaltyBtn = new QPushButton("Рассчитать гонорар");
    connect(signBtn, &QPushButton::clicked, this, &MainWindow::onSignContract);
    connect(editBtn, &QPushButton::clicked, this, &MainWindow::onEditContract);
    connect(removeBtn, &QPushButton::clicked, this, &MainWindow::onRemoveContract);
    connect(statusBtn, &QPushButton::clicked, this, &MainWindow::onChangeContractStatus);
    connect(royaltyBtn, &QPushButton::clicked, this, &MainWindow::onCalculateRoyalty);

    auto* contractTab = new QWidget;
    auto* contractLayout = new QVBoxLayout(contractTab);
    auto* contractSortRow = new QHBoxLayout;
    contractSortRow->addWidget(new QLabel("Сортировка:"));
    contractSortRow->addWidget(contractSortBox_);
    contractSortRow->addWidget(contractOrderBox_);
    contractSortRow->addStretch();
    contractLayout->addLayout(contractSortRow);
    contractLayout->addWidget(contractView_);
    auto* contractButtons = new QHBoxLayout;
    contractButtons->addWidget(signBtn);
    contractButtons->addWidget(editBtn);
    contractButtons->addWidget(removeBtn);
    contractButtons->addWidget(statusBtn);
    contractButtons->addWidget(royaltyBtn);
    contractButtons->addStretch();
    contractLayout->addLayout(contractButtons);
    tabs->addTab(contractTab, "Договоры");

    setCentralWidget(tabs);
    statusBar()->showMessage("Готово");
}

int MainWindow::selectedId(QTableView* view) {
    const QModelIndex idx = view->currentIndex();
    if (!idx.isValid()) return -1;
    return view->model()->data(view->model()->index(idx.row(), 0)).toInt();
}

void MainWindow::showError(const PublishingException& e) {
    QMessageBox::critical(this, "Ошибка", QString::fromStdString(e.what()));
}

void MainWindow::refreshGenres() {
    const bool wasBlocked = genreBox_->blockSignals(true);
    genreBox_->clear();
    genreBox_->addItem("Все жанры");
    std::vector<std::string> genres;
    for (const auto& p : house_->publications())
        if (std::find(genres.begin(), genres.end(), p->getGenre()) == genres.end())
            genres.push_back(p->getGenre());
    std::sort(genres.begin(), genres.end());
    for (const auto& g : genres) genreBox_->addItem(QString::fromStdString(g));
    genreBox_->blockSignals(wasBlocked);
}

void MainWindow::refreshAll() {
    // сбрасываем поиск (без лишних сигналов), сортировка остаётся выбранной
    for (QLineEdit* edit : {authorSearchEdit_, searchEdit_}) {
        const bool wasBlocked = edit->blockSignals(true);
        edit->clear();
        edit->blockSignals(wasBlocked);
    }
    refreshGenres();
    sortPublicationsFromUi();
    sortContractsFromUi();
    authorModel_->refresh();
    publicationModel_->refresh();
    contractModel_->refresh();
}

void MainWindow::sortPublicationsFromUi() {
    house_->sortPublications(static_cast<PublicationSortKey>(pubSortBox_->currentData().toInt()),
                             pubOrderBox_->currentIndex() == 0);
}

void MainWindow::sortContractsFromUi() {
    house_->sortContracts(static_cast<ContractSortKey>(contractSortBox_->currentData().toInt()),
                          contractOrderBox_->currentIndex() == 0);
}

// Поиск по названию и фильтр по жанру работают вместе
void MainWindow::applyFilters() {
    const QString text = searchEdit_->text().trimmed();
    const bool byGenre = genreBox_->currentIndex() > 0;
    const std::string genre = genreBox_->currentText().toStdString();

    std::vector<PublicationPtr> list;
    if (!text.isEmpty()) {
        list = house_->searchByTitle(text.toStdString());
        if (byGenre)
            std::erase_if(list, [&genre](const PublicationPtr& p) { return p->getGenre() != genre; });
    } else if (byGenre) {
        list = house_->filterByGenre(genre);
    } else {
        list = house_->publications().getAll();
    }
    publicationModel_->showOnly(list);
}

void MainWindow::onSearch() { applyFilters(); }
void MainWindow::onFilterByGenre() { applyFilters(); }

void MainWindow::onSortPublications() {
    sortPublicationsFromUi();
    applyFilters();   // порядок сохраняется и при включённом поиске/фильтре
}

void MainWindow::onSortContracts() {
    sortContractsFromUi();
    contractModel_->refresh();
}

void MainWindow::onSearchAuthors() {
    const QString text = authorSearchEdit_->text().trimmed();
    authorModel_->showOnly(text.isEmpty() ? house_->authors().getAll()
                                          : house_->searchAuthors(text.toStdString()));
}

void MainWindow::onAddAuthor() {
    AuthorDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    try {
        house_->addAuthor(dlg.getAuthor());
        refreshAll();
        statusBar()->showMessage("Автор добавлен");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onAddPublication() {
    if (house_->authors().size() == 0) {
        QMessageBox::information(this, "Нет авторов", "Сначала добавьте хотя бы одного автора.");
        return;
    }
    PublicationDialog dlg(house_->authors(), this);
    if (dlg.exec() != QDialog::Accepted) return;
    try {
        house_->addPublication(dlg.getPublication());
        refreshAll();
        statusBar()->showMessage("Издание добавлено");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onRemovePublication() {
    const int id = selectedId(publicationView_);
    if (id < 0) {
        QMessageBox::information(this, "Удаление", "Выберите издание в таблице.");
        return;
    }
    const auto answer = QMessageBox::question(
        this, "Удаление", "Удалить издание вместе со всеми договорами на него?");
    if (answer != QMessageBox::Yes) return;
    try {
        house_->removePublication(id);
        refreshAll();
        statusBar()->showMessage("Издание удалено");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onSignContract() {
    if (house_->publications().size() == 0) {
        QMessageBox::information(this, "Нет изданий", "Сначала добавьте издание.");
        return;
    }
    ContractDialog dlg(house_->authors(), house_->publications(), this);
    if (dlg.exec() != QDialog::Accepted) return;
    try {
        house_->signContract(dlg.authorId(), dlg.publicationId(), dlg.royaltyPercent(),
                             dlg.signDate(), dlg.expiryDate());
        refreshAll();
        statusBar()->showMessage("Договор заключён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onEditContract() {
    const int id = selectedId(contractView_);
    if (id < 0) {
        QMessageBox::information(this, "Изменение", "Выберите договор в таблице.");
        return;
    }
    try {
        const ContractPtr contract = house_->contracts().findById(id);
        ContractDialog dlg(house_->authors(), house_->publications(), this, contract.get());
        if (dlg.exec() != QDialog::Accepted) return;
        house_->updateContract(id, dlg.authorId(), dlg.publicationId(), dlg.royaltyPercent(),
                               dlg.signDate(), dlg.expiryDate());
        refreshAll();
        statusBar()->showMessage("Условия договора изменены");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onRemoveContract() {
    const int id = selectedId(contractView_);
    if (id < 0) {
        QMessageBox::information(this, "Удаление", "Выберите договор в таблице.");
        return;
    }
    const auto answer = QMessageBox::question(
        this, "Удаление", "Удалить договор №" + QString::number(id) + "?");
    if (answer != QMessageBox::Yes) return;
    try {
        house_->removeContract(id);
        refreshAll();
        statusBar()->showMessage("Договор удалён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onChangeContractStatus() {
    const int id = selectedId(contractView_);
    if (id < 0) {
        QMessageBox::information(this, "Статус", "Выберите договор в таблице.");
        return;
    }
    QStringList items;
    for (ContractStatus s : kStatuses) items << QString::fromUtf8(toString(s));
    bool ok = false;
    const QString chosen = QInputDialog::getItem(this, "Статус договора", "Новый статус:",
                                                 items, 0, false, &ok);
    if (!ok) return;
    try {
        house_->changeContractStatus(id, kStatuses[items.indexOf(chosen)]);
        contractModel_->refresh();
        statusBar()->showMessage("Статус изменён");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onCalculateRoyalty() {
    const int id = selectedId(contractView_);
    if (id < 0) {
        QMessageBox::information(this, "Гонорар", "Выберите договор в таблице.");
        return;
    }
    bool ok = false;
    const double revenue = QInputDialog::getDouble(this, "Расчёт гонорара",
                                                   "Выручка от продаж (BYN):", 1000.0, 0.0,
                                                   1e9, 2, &ok);
    if (!ok) return;
    try {
        const double royalty = house_->calculateRoyalty(id, revenue);
        QMessageBox::information(this, "Гонорар автора",
                                 "Гонорар по договору №" + QString::number(id) + ": " +
                                     QString::number(royalty, 'f', 2) + " BYN");
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onSave() {
    try {
        house_->saveAll(*storage_);
        statusBar()->showMessage("Сохранено в " + QString::fromStdString(storage_->dataDir()));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

void MainWindow::onLoadSamples() {
    const auto answer = QMessageBox::question(
        this, "Примеры данных", "Текущие данные будут заменены примерами. Продолжить?");
    if (answer != QMessageBox::Yes) return;
    house_->loadSampleData();
    refreshAll();
    statusBar()->showMessage("Загружены примеры данных");
}

void MainWindow::onLoad() {
    const auto answer = QMessageBox::question(
        this, "Загрузка", "Текущие данные будут заменены загруженными. Продолжить?");
    if (answer != QMessageBox::Yes) return;
    try {
        house_->loadAll(*storage_);
        refreshAll();
        statusBar()->showMessage("Данные загружены из " +
                                 QString::fromStdString(storage_->dataDir()));
    } catch (const PublishingException& e) {
        showError(e);
    }
}

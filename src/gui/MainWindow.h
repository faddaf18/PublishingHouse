#pragma once
#include <QMainWindow>
#include <memory>
#include "core/FileStorage.h"
#include "core/PublishingHouse.h"

class QAbstractItemModel;
class AuthorTableModel;
class PublicationTableModel;
class ContractTableModel;
class QComboBox;
class QLineEdit;
class QTableView;

class MainWindow : public QMainWindow {
    Q_OBJECT
    // Порядок важен: сначала данные, потом модели, которые на них ссылаются
    std::unique_ptr<PublishingHouse> house_;
    std::unique_ptr<FileStorage> storage_;

    AuthorTableModel* authorModel_;
    PublicationTableModel* publicationModel_;
    ContractTableModel* contractModel_;

    QTableView* authorView_;
    QTableView* publicationView_;
    QTableView* contractView_;
    QLineEdit* authorSearchEdit_;
    QLineEdit* searchEdit_;
    QComboBox* genreBox_;
    QComboBox* pubSortBox_;
    QComboBox* pubOrderBox_;
    QComboBox* contractSortBox_;
    QComboBox* contractOrderBox_;

    void buildUi();
    QTableView* createView(QAbstractItemModel* model);
    void refreshAll();      // обновить таблицы и сбросить поиск/фильтр
    void refreshGenres();   // заполнить список жанров
    void applyFilters();    // показать издания с учётом поиска и жанра
    void sortPublicationsFromUi();   // применить выбранную сортировку изданий
    void sortContractsFromUi();      // применить выбранную сортировку договоров
    static int selectedId(QTableView* view);   // id из первого столбца выбранной строки
    void showError(const PublishingException& e);

private slots:
    void onAddAuthor();
    void onAddPublication();
    void onRemovePublication();
    void onSignContract();
    void onEditContract();
    void onRemoveContract();
    void onChangeContractStatus();
    void onCalculateRoyalty();
    void onSearch();
    void onFilterByGenre();
    void onSortPublications();
    void onSortContracts();
    void onSearchAuthors();
    void onSave();
    void onLoad();
    void onLoadSamples();

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
};

#pragma once
#include <string>
#include <utility>
#include <vector>
#include "Author.h"
#include "Contract.h"
#include "Publication.h"
#include "Repository.h"

class FileStorage;

// По какому полю сортировать издания / договоры
enum class PublicationSortKey { Id, Title, Author, Genre, Year, Type, Cost, Days };
enum class ContractSortKey { Id, AuthorName, PublicationTitle, Royalty, SignDate, ExpiryDate, Status };

// Главный класс предметной области: хранит авторов, издания и договоры
class PublishingHouse {
    Repository<Author> authors_;
    Repository<Publication> publications_;
    Repository<Contract> contracts_;

    // Общая проверка условий договора для signContract и updateContract
    std::pair<AuthorPtr, PublicationPtr> checkTerms(int authorId, int publicationId,
                                                    double royaltyPercent,
                                                    const std::string& signDate,
                                                    const std::string& expiryDate) const;

    friend class FileStorage;   // загрузка восстанавливает репозитории напрямую
public:
    void addAuthor(Author author);                    // id назначается автоматически
    void addPublication(PublicationPtr publication);  // id назначается автоматически
    void removePublication(int id);                   // вместе с договорами на него
    PublicationPtr findPublication(int id) const;

    Contract& signContract(int authorId, int publicationId, double royaltyPercent,
                           std::string signDate, std::string expiryDate);
    Contract& updateContract(int contractId, int authorId, int publicationId,
                             double royaltyPercent, std::string signDate,
                             std::string expiryDate);   // изменить условия полностью
    void removeContract(int contractId);
    void changeContractStatus(int contractId, ContractStatus status);

    std::vector<PublicationPtr> searchByTitle(const std::string& text) const;
    std::vector<PublicationPtr> filterByGenre(const std::string& genre) const;
    void sortPublicationsByYear();
    void sortPublications(PublicationSortKey key, bool ascending);
    void sortContracts(ContractSortKey key, bool ascending);
    std::vector<AuthorPtr> searchAuthors(const std::string& text) const;   // поиск по ФИО

    // Гонорар автора по договору с выручки revenue
    double calculateRoyalty(int contractId, double revenue) const;

    const Repository<Author>& authors() const { return authors_; }
    const Repository<Publication>& publications() const { return publications_; }
    const Repository<Contract>& contracts() const { return contracts_; }

    void loadSampleData();   // заменить текущие данные демонстрационными

    void saveAll(const FileStorage& storage) const;
    void loadAll(const FileStorage& storage);
};

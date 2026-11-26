#include "PublishingHouse.h"
#include <utility>
#include <algorithm>
#include "EBook.h"
#include "Exceptions.h"
#include "FileStorage.h"
#include "PrintBook.h"
#include "Utils.h"

void PublishingHouse::addAuthor(Author author) {
    auto created = std::make_shared<Author>(authors_.nextId(), "", "", "", "", "");
    created->setName(author.getLastName(), author.getFirstName(), author.getMiddleName());
    created->setContacts(author.getEmail(), author.getPhone());
    authors_.add(std::move(created));
}

void PublishingHouse::addPublication(PublicationPtr publication) {
    if (!publication) throw InvalidInputException("издание");
    if (!util::isValidTitle(publication->getTitle())) throw InvalidInputException("название");
    if (!util::isValidName(publication->getGenre())) throw InvalidInputException("жанр");
    if (publication->getYear() < 1450 || publication->getYear() > 2100)
        throw InvalidInputException("год издания");
    authors_.findById(publication->getAuthorId());   // автор должен существовать

    if (auto pb = std::dynamic_pointer_cast<PrintBook>(publication)) {
        if (pb->getPageCount() <= 0) throw InvalidInputException("число страниц");
        if (pb->getPrintRun() <= 0) throw InvalidInputException("тираж");
    } else if (auto eb = std::dynamic_pointer_cast<EBook>(publication)) {
        if (eb->getFileSizeMb() <= 0) throw InvalidInputException("размер файла");
    }
    publication->setId(publications_.nextId());
    publications_.add(std::move(publication));
}

void PublishingHouse::removePublication(int id) {
    publications_.findById(id);   // бросит ObjectNotFoundException, если нет
    // договоры хранят сырые указатели, поэтому удаляем их раньше самого издания
    std::vector<int> toRemove;
    for (const auto& c : contracts_)
        if (c->getPublication()->getId() == id) toRemove.push_back(c->getId());
    for (int cid : toRemove) contracts_.removeById(cid);
    publications_.removeById(id);
}

PublicationPtr PublishingHouse::findPublication(int id) const {
    return publications_.findById(id);
}

std::pair<AuthorPtr, PublicationPtr> PublishingHouse::checkTerms(
    int authorId, int publicationId, double royaltyPercent, const std::string& signDate,
    const std::string& expiryDate) const {
    auto author = authors_.findById(authorId);
    auto publication = publications_.findById(publicationId);
    if (publication->getAuthorId() != authorId)
        throw PublishingException("Выбранный автор не является автором этого издания");
    if (royaltyPercent <= 0.0 || royaltyPercent > 100.0)
        throw InvalidInputException("процент роялти");
    if (signDate.empty()) throw InvalidInputException("дата подписания");
    if (expiryDate.empty() || expiryDate <= signDate)
        throw InvalidInputException("срок действия договора");
    return {author, publication};
}

Contract& PublishingHouse::signContract(int authorId, int publicationId, double royaltyPercent,
                                        std::string signDate, std::string expiryDate) {
    auto [author, publication] =
        checkTerms(authorId, publicationId, royaltyPercent, signDate, expiryDate);
    auto contract = std::make_shared<Contract>(contracts_.nextId(), author.get(), publication.get(),
                                               royaltyPercent, std::move(signDate),
                                               std::move(expiryDate));
    contract->setStatus(ContractStatus::Signed);
    contracts_.add(contract);
    return *contract;
}

Contract& PublishingHouse::updateContract(int contractId, int authorId, int publicationId,
                                          double royaltyPercent, std::string signDate,
                                          std::string expiryDate) {
    auto contract = contracts_.findById(contractId);
    auto [author, publication] =
        checkTerms(authorId, publicationId, royaltyPercent, signDate, expiryDate);
    contract->setTerms(author.get(), publication.get(), royaltyPercent, std::move(signDate),
                       std::move(expiryDate));
    return *contract;
}

void PublishingHouse::removeContract(int contractId) { contracts_.removeById(contractId); }

void PublishingHouse::changeContractStatus(int contractId, ContractStatus status) {
    auto contract = contracts_.findById(contractId);
    bool reviving = status == ContractStatus::Signed || status == ContractStatus::Active;
    if (reviving && contract->isExpired(util::todayIso()))
        throw ContractExpiredException(contractId);
    contract->setStatus(status);
}

std::vector<PublicationPtr> PublishingHouse::searchByTitle(const std::string& text) const {
    std::string needle = util::toLowerUtf8(text);
    return publications_.findIf([&needle](const Publication& p) {
        return util::toLowerUtf8(p.getTitle()).find(needle) != std::string::npos;
    });
}

std::vector<PublicationPtr> PublishingHouse::filterByGenre(const std::string& genre) const {
    return publications_.findIf([&genre](const Publication& p) { return p.getGenre() == genre; });
}

namespace {
template <typename T>
int three(const T& x, const T& y) { return x < y ? -1 : (y < x ? 1 : 0); }
}

void PublishingHouse::sortPublicationsByYear() { sortPublications(PublicationSortKey::Year, true); }

void PublishingHouse::sortPublications(PublicationSortKey key, bool ascending) {
    auto authorName = [this](int id) {
        try { return util::toLowerUtf8(authors_.findById(id)->getFullName()); }
        catch (const PublishingException&) { return std::string(); }
    };
    publications_.sortBy([&](const PublicationPtr& a, const PublicationPtr& b) {
        int c = 0;
        switch (key) {
            case PublicationSortKey::Id:    c = three(a->getId(), b->getId()); break;
            case PublicationSortKey::Title:
                c = three(util::toLowerUtf8(a->getTitle()), util::toLowerUtf8(b->getTitle())); break;
            case PublicationSortKey::Author:
                c = three(authorName(a->getAuthorId()), authorName(b->getAuthorId())); break;
            case PublicationSortKey::Genre:
                c = three(util::toLowerUtf8(a->getGenre()), util::toLowerUtf8(b->getGenre())); break;
            case PublicationSortKey::Year:  c = three(a->getYear(), b->getYear()); break;
            case PublicationSortKey::Type:  c = three(a->typeName(), b->typeName()); break;
            case PublicationSortKey::Cost:  c = three(a->calculateCost(), b->calculateCost()); break;
            case PublicationSortKey::Days:  c = three(a->productionDays(), b->productionDays()); break;
        }
        if (c == 0) return a->getId() < b->getId();   // при равенстве — по номеру
        return ascending ? c < 0 : c > 0;
    });
}

void PublishingHouse::sortContracts(ContractSortKey key, bool ascending) {
    contracts_.sortBy([&](const ContractPtr& a, const ContractPtr& b) {
        int c = 0;
        switch (key) {
            case ContractSortKey::Id:         c = three(a->getId(), b->getId()); break;
            case ContractSortKey::AuthorName:
                c = three(util::toLowerUtf8(a->getAuthor()->getFullName()),
                          util::toLowerUtf8(b->getAuthor()->getFullName())); break;
            case ContractSortKey::PublicationTitle:
                c = three(util::toLowerUtf8(a->getPublication()->getTitle()),
                          util::toLowerUtf8(b->getPublication()->getTitle())); break;
            case ContractSortKey::Royalty:    c = three(a->getRoyaltyPercent(), b->getRoyaltyPercent()); break;
            case ContractSortKey::SignDate:   c = three(a->getSignDate(), b->getSignDate()); break;
            case ContractSortKey::ExpiryDate: c = three(a->getExpiryDate(), b->getExpiryDate()); break;
            case ContractSortKey::Status:
                c = three(static_cast<int>(a->getStatus()), static_cast<int>(b->getStatus())); break;
        }
        if (c == 0) return a->getId() < b->getId();
        return ascending ? c < 0 : c > 0;
    });
}

// Поиск по ФИО: слова можно вводить в любом порядке и частями («петр иван»)
std::vector<AuthorPtr> PublishingHouse::searchAuthors(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;
    for (char ch : util::toLowerUtf8(text)) {
        if (ch == ' ' || ch == '\t') {
            if (!current.empty()) tokens.push_back(std::move(current));
            current.clear();
        } else {
            current += ch;
        }
    }
    if (!current.empty()) tokens.push_back(std::move(current));

    return authors_.findIf([&tokens](const Author& a) {
        const std::string full = util::toLowerUtf8(a.getFullName());
        for (const auto& t : tokens)
            if (full.find(t) == std::string::npos) return false;
        return true;
    });
}

double PublishingHouse::calculateRoyalty(int contractId, double revenue) const {
    auto contract = contracts_.findById(contractId);
    if (contract->getStatus() == ContractStatus::Expired ||
        contract->isExpired(util::todayIso()))
        throw ContractExpiredException(contractId);
    if (revenue < 0) throw InvalidInputException("выручка");
    return contract->calculateRoyalty(revenue);
}

void PublishingHouse::loadSampleData() {
    contracts_.clear();   // договоры хранят указатели, поэтому очищаем их первыми
    publications_.clear();
    authors_.clear();

    addAuthor(Author(0, "Иванов", "Алексей", "Сергеевич", "ivanov@example.by", "+375 29 111-22-33"));
    addAuthor(Author(0, "Смирнова", "Елена", "Викторовна", "smirnova@example.by", "+375 33 222-33-44"));
    addAuthor(Author(0, "Кузнецов", "Дмитрий", "Андреевич", "kuznetsov@example.by", "+375 44 333-44-55"));

    addPublication(std::make_shared<PrintBook>(0, "Тихий берег", "Роман", 2022, 1, 384,
                                               CoverType::Hard, 3000));
    addPublication(std::make_shared<PrintBook>(0, "Дорога к дому", "Проза", 2020, 1, 256,
                                               CoverType::Soft, 2000));
    addPublication(std::make_shared<PrintBook>(0, "Сказки северного леса", "Детская литература",
                                               2023, 2, 96, CoverType::Hard, 5000));
    addPublication(std::make_shared<EBook>(0, "Город под дождём", "Детектив", 2024, 2, 3.2,
                                           EBookFormat::EPUB));
    addPublication(std::make_shared<EBook>(0, "Основы программирования на C++", "Учебник", 2021, 3,
                                           18.5, EBookFormat::PDF));

    signContract(1, 1, 12.0, "2022-02-01", "2030-02-01");
    changeContractStatus(1, ContractStatus::Active);
    signContract(2, 3, 10.0, "2023-03-15", "2028-03-15");                 // статус «Подписан»
    signContract(2, 4, 8.0, "2024-05-10", "2029-05-10");
    changeContractStatus(3, ContractStatus::Active);
    signContract(3, 5, 15.0, "2021-09-01", "2023-09-01");
    changeContractStatus(4, ContractStatus::Expired);                      // срок вышел
}

void PublishingHouse::saveAll(const FileStorage& storage) const { storage.saveAll(*this); }
void PublishingHouse::loadAll(const FileStorage& storage) { storage.loadAll(*this); }

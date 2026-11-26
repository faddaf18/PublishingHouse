#include "FileStorage.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <type_traits>
#include "Author.h"
#include "Contract.h"
#include "EBook.h"
#include "Exceptions.h"
#include "PrintBook.h"
#include "PublishingHouse.h"

FileStorage::FileStorage(std::string dataDir)
    : dataDir_(std::move(dataDir)),
      authorsFile_(dataDir_ + "/authors.txt"),
      publicationsFile_(dataDir_ + "/publications.txt"),
      contractsFile_(dataDir_ + "/contracts.txt") {}

// Запись: по одному объекту в строке, через operator<<
template <typename T>
void FileStorage::save(const Repository<T>& repo, const std::string& fileName) const {
    std::ofstream out(fileName, std::ios::trunc);
    if (!out) throw PublishingException("Не удалось открыть файл для записи: " + fileName);
    for (const auto& item : repo) out << *item << '\n';
    if (!out) throw PublishingException("Ошибка записи в файл: " + fileName);
}

// Чтение: строка за строкой. Отсутствующий файл = пустой репозиторий.
// Для Publication нужна фабрика (readPublication), для остальных — operator>>.
template <typename T>
void FileStorage::load(Repository<T>& repo, const std::string& fileName) const {
    std::ifstream in(fileName);
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        std::shared_ptr<T> item;
        if constexpr (std::is_same_v<T, Publication>) {
            item = readPublication(iss);
        } else {
            item = std::make_shared<T>();
            iss >> *item;
        }
        if (!item || iss.fail()) throw FileCorruptedException(fileName);
        try {
            repo.add(item);
        } catch (const PublishingException&) {
            throw FileCorruptedException(fileName);
        }
    }
}

// Определяем тип по первому слову строки, создаём объект и читаем его целиком
PublicationPtr FileStorage::readPublication(std::istream& is) const {
    auto start = is.tellg();
    std::string tag;
    is >> tag;
    is.clear();
    is.seekg(start);

    PublicationPtr p;
    if (tag == "PrintBook")
        p = std::make_shared<PrintBook>(0, "", "", 0, 0, 0, CoverType::Soft, 0);
    else if (tag == "EBook")
        p = std::make_shared<EBook>(0, "", "", 0, 0, 0.0, EBookFormat::PDF);
    else
        return nullptr;
    is >> *p;
    return p;
}

void FileStorage::saveAll(const PublishingHouse& house) const {
    std::error_code ec;
    std::filesystem::create_directories(dataDir_, ec);
    if (ec) throw PublishingException("Не удалось создать папку: " + dataDir_);
    save(house.authors_, authorsFile_);
    save(house.publications_, publicationsFile_);
    save(house.contracts_, contractsFile_);
}

void FileStorage::loadAll(PublishingHouse& house) const {
    // Сначала читаем во временные репозитории: при ошибке данные в программе не портятся
    Repository<Author> authors;
    Repository<Publication> publications;
    Repository<Contract> contracts;

    load(authors, authorsFile_);
    load(publications, publicationsFile_);
    for (const auto& p : publications) {
        try { authors.findById(p->getAuthorId()); }
        catch (const PublishingException&) { throw FileCorruptedException(publicationsFile_); }
    }

    // Договоры: id автора и издания заменяем указателями
    std::ifstream in(contractsFile_);
    std::string line;
    while (in && std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        int id, authorId, publicationId, status;
        double royalty;
        std::string signDate, expiryDate;
        if (!(iss >> id >> authorId >> publicationId >> royalty
                  >> std::quoted(signDate) >> std::quoted(expiryDate) >> status) ||
            status < 0 || status > 4)
            throw FileCorruptedException(contractsFile_);
        try {
            auto author = authors.findById(authorId);
            auto publication = publications.findById(publicationId);
            auto c = std::make_shared<Contract>(id, author.get(), publication.get(),
                                                royalty, signDate, expiryDate);
            c->setStatus(static_cast<ContractStatus>(status));
            contracts.add(c);
        } catch (const PublishingException&) {
            throw FileCorruptedException(contractsFile_);
        }
    }

    house.authors_ = std::move(authors);
    house.publications_ = std::move(publications);
    house.contracts_ = std::move(contracts);
}

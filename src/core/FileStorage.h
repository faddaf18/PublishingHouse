#pragma once
#include <iosfwd>
#include <string>
#include "Publication.h"
#include "Repository.h"

class PublishingHouse;

// Текстовое хранилище: по одному файлу на каждый вид объектов
class FileStorage {
    std::string dataDir_;
    std::string authorsFile_;
    std::string publicationsFile_;
    std::string contractsFile_;

    template <typename T>
    void save(const Repository<T>& repo, const std::string& fileName) const;
    template <typename T>
    void load(Repository<T>& repo, const std::string& fileName) const;

    PublicationPtr readPublication(std::istream& is) const;
public:
    explicit FileStorage(std::string dataDir);

    const std::string& dataDir() const { return dataDir_; }

    void saveAll(const PublishingHouse& house) const;
    void loadAll(PublishingHouse& house) const;
};

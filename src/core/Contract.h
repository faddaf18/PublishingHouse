#pragma once
#include <compare>
#include <iosfwd>
#include <memory>
#include <string>
#include <utility>
#include "Author.h"
#include "Publication.h"

enum class ContractStatus { Draft, Signed, Active, Expired, Terminated };

inline const char* toString(ContractStatus s) {
    switch (s) {
        case ContractStatus::Draft:      return "Черновик";
        case ContractStatus::Signed:     return "Подписан";
        case ContractStatus::Active:     return "Действует";
        case ContractStatus::Expired:    return "Истёк";
        case ContractStatus::Terminated: return "Расторгнут";
    }
    return "?";
}

// Авторский договор между автором и изданием. Даты хранятся строкой yyyy-MM-dd.
class Contract {
    int id_;
    Author* author_;
    Publication* publication_;
    double royaltyPercent_;
    std::string signDate_;
    std::string expiryDate_;
    ContractStatus status_ = ContractStatus::Draft;
public:
    Contract(int id, Author* author, Publication* publication,
             double royaltyPercent, std::string signDate, std::string expiryDate);

    int getId() const { return id_; }
    Author* getAuthor() const { return author_; }
    Publication* getPublication() const { return publication_; }
    double getRoyaltyPercent() const { return royaltyPercent_; }
    const std::string& getSignDate() const { return signDate_; }
    const std::string& getExpiryDate() const { return expiryDate_; }
    ContractStatus getStatus() const { return status_; }
    void setStatus(ContractStatus status) { status_ = status; }

    // Полная замена условий договора (статус не меняется)
    void setTerms(Author* author, Publication* publication, double royaltyPercent,
                  std::string signDate, std::string expiryDate) {
        author_ = author;
        publication_ = publication;
        royaltyPercent_ = royaltyPercent;
        signDate_ = std::move(signDate);
        expiryDate_ = std::move(expiryDate);
    }

    // Гонорар автора с выручки (revenue) по договору
    double calculateRoyalty(double revenue) const { return revenue * royaltyPercent_ / 100.0; }
    bool isExpired(const std::string& today) const { return expiryDate_ < today; }

    bool operator==(const Contract& other) const { return id_ == other.id_; }
    std::strong_ordering operator<=>(const Contract& other) const { return id_ <=> other.id_; }

    friend std::ostream& operator<<(std::ostream& os, const Contract& c);
};

using ContractPtr = std::shared_ptr<Contract>;

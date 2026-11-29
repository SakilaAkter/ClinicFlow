#pragma once
#include "Models.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

template <typename T>
class IIterator {
public:
    virtual ~IIterator() = default;
    virtual bool hasNext() const = 0;
    virtual T next() = 0;
};

class StatusFilterIterator : public IIterator<std::shared_ptr<Appointment>> {
    const std::vector<std::shared_ptr<Appointment>>& items_;
    std::string statusFilter_; // Empty string = match all
    size_t index_ = 0;

    void advanceToMatch() {
        while (index_ < items_.size()) {
            if (statusFilter_.empty() || items_[index_]->getStatus() == statusFilter_) {
                break;
            }
            ++index_;
        }
    }

public:
    StatusFilterIterator(const std::vector<std::shared_ptr<Appointment>>& items, std::string statusFilter = "")
        : items_(items), statusFilter_(std::move(statusFilter)) {
        advanceToMatch();
    }

    bool hasNext() const override { return index_ < items_.size(); }

    std::shared_ptr<Appointment> next() override {
        if (!hasNext()) {
            throw std::out_of_range("No more appointments");
        }
        auto current = items_[index_++];
        advanceToMatch();
        return current;
    }
};

class AppointmentCollection {
    std::vector<std::shared_ptr<Appointment>> items_;

public:
    void add(std::shared_ptr<Appointment> appt) { items_.push_back(std::move(appt)); }

    std::shared_ptr<Appointment> findById(int id) const {
        for (const auto& appt : items_) {
            if (appt->getId() == id) return appt;
        }
        return nullptr;
    }

    size_t size() const { return items_.size(); }

    std::unique_ptr<IIterator<std::shared_ptr<Appointment>>> createIterator(const std::string& statusFilter = "") const {
        return std::make_unique<StatusFilterIterator>(items_, statusFilter);
    }
};
#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// --- Domain Models ---
struct Patient {
    int id;
    std::string name;
};

class Appointment {
public:
    int id;
    int patientId;
    std::string doctor;
    std::string status; // "BOOKED", "COMPLETED", "CANCELLED"

    Appointment(int id, int pid, std::string doc, std::string st = "BOOKED")
        : id(id), patientId(pid), doctor(std::move(doc)), status(std::move(st)) {}
    virtual ~Appointment() = default;

    virtual double getFee() const = 0;
    virtual std::string getType() const = 0;
};

class RegularAppointment : public Appointment {
public:
    using Appointment::Appointment;
    double getFee() const override { return 50.0; }
    std::string getType() const override { return "REGULAR"; }
};

class EmergencyAppointment : public Appointment {
public:
    using Appointment::Appointment;
    double getFee() const override { return 120.0; }
    std::string getType() const override { return "EMERGENCY"; }
};

// --- Pattern 1 (Creational): Factory Method ---
class AppointmentFactory {
public:
    virtual ~AppointmentFactory() = default;
    virtual std::shared_ptr<Appointment> create(
        int id, int pid, const std::string& doc, const std::string& status = "BOOKED") const = 0;
};

class RegularFactory : public AppointmentFactory {
public:
    std::shared_ptr<Appointment> create(
        int id, int pid, const std::string& doc, const std::string& status = "BOOKED") const override {
        return std::make_shared<RegularAppointment>(id, pid, doc, status);
    }
};

class EmergencyFactory : public AppointmentFactory {
public:
    std::shared_ptr<Appointment> create(
        int id, int pid, const std::string& doc, const std::string& status = "BOOKED") const override {
        return std::make_shared<EmergencyAppointment>(id, pid, doc, status);
    }
};

// --- Pattern 2 (Behavioral): Iterator ---
class StatusIterator {
    const std::vector<std::shared_ptr<Appointment>>& items_;
    std::string filter_;
    size_t idx_ = 0;

    void skipNonMatching() {
        while (idx_ < items_.size() && !filter_.empty() && items_[idx_]->status != filter_) {
            ++idx_;
        }
    }

public:
    StatusIterator(const std::vector<std::shared_ptr<Appointment>>& items, std::string filter = "")
        : items_(items), filter_(std::move(filter)) {
        skipNonMatching();
    }

    bool hasNext() const { return idx_ < items_.size(); }

    std::shared_ptr<Appointment> next() {
        if (!hasNext()) throw std::out_of_range("End of appointments");
        auto cur = items_[idx_++];
        skipNonMatching();
        return cur;
    }
};

// --- External Dependency Interfaces (for GoogleMock & Persistence) ---
class IStorage {
public:
    virtual ~IStorage() = default;
    virtual void save(const std::vector<std::shared_ptr<Appointment>>& list) = 0;
    virtual std::vector<std::shared_ptr<Appointment>> load() = 0;
};

class IPaymentGateway {
public:
    virtual ~IPaymentGateway() = default;
    virtual bool charge(int patientId, double amount) = 0;
};

class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void send(int patientId, const std::string& msg) = 0;
};
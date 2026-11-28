#pragma once
#include "ClinicModels.hpp"

class IClinicMediator {
public:
    virtual ~IClinicMediator() = default;
    virtual void notify(const std::string& event, int appointmentId) = 0;
};

// Module 1: Patient Registry
class PatientModule {
    std::vector<Patient> patients_;
    int nextId_ = 1;
public:
    Patient registerPatient(const std::string& name);
    bool exists(int id) const;
};

// Module 2: Appointment Scheduling
class AppointmentModule {
    std::vector<std::shared_ptr<Appointment>> list_;
    IStorage& storage_;
    IClinicMediator* mediator_ = nullptr;
    int nextId_ = 1;
public:
    explicit AppointmentModule(IStorage& storage);
    void setMediator(IClinicMediator* m) { mediator_ = m; }

    std::shared_ptr<Appointment> book(int patientId, const std::string& doctor, const AppointmentFactory& factory);
    bool complete(int appointmentId);
    bool cancel(int appointmentId);
    std::shared_ptr<Appointment> find(int appointmentId) const;
    StatusIterator iterator(const std::string& statusFilter = "") const { return StatusIterator(list_, statusFilter); }
};

// Module 3: Billing & Payment
class BillingModule {
    IPaymentGateway& gateway_;
public:
    explicit BillingModule(IPaymentGateway& g) : gateway_(g) {}
    bool pay(const Appointment& appt) { return gateway_.charge(appt.patientId, appt.getFee()); }
};

// Module 4: Notification
class NotificationModule {
    INotifier& notifier_;
public:
    explicit NotificationModule(INotifier& n) : notifier_(n) {}
    void alert(int patientId, const std::string& msg) { notifier_.send(patientId, msg); }
};

// Pattern 3 (Behavioral): Mediator
class ClinicMediator : public IClinicMediator {
    AppointmentModule& appts_;
    BillingModule& billing_;
    NotificationModule& notif_;
public:
    ClinicMediator(AppointmentModule& a, BillingModule& b, NotificationModule& n);
    void notify(const std::string& event, int appointmentId) override;
};

// Module 5: Persistent Storage (CSV)
class CsvStorage : public IStorage {
    std::string path_;
public:
    explicit CsvStorage(std::string path) : path_(std::move(path)) {}
    void save(const std::vector<std::shared_ptr<Appointment>>& list) override;
    std::vector<std::shared_ptr<Appointment>> load() override;
};
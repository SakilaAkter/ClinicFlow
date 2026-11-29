#pragma once
#include "AppointmentFactory.hpp"
#include "AppointmentIterator.hpp"
#include "Interfaces.hpp"
#include <memory>
#include <string>
#include <vector>

class AppointmentModule;
class BillingModule;
class NotificationModule;

// --- Mediator Interface ---
class IClinicMediator {
public:
    virtual ~IClinicMediator() = default;
    virtual void notify(const std::string& sender, const std::string& event, int appointmentId) = 0;
};

// --- Module 1: Patient Registry ---
class PatientModule {
    std::vector<Patient> patients_;
    int nextId_ = 1;

public:
    Patient registerPatient(const std::string& name);
    bool exists(int patientId) const;
    const Patient* findById(int patientId) const;
};

// --- Module 2: Appointment Scheduling ---
class AppointmentModule {
    AppointmentCollection collection_;
    IStorage& storage_;
    IClinicMediator* mediator_ = nullptr;
    int nextId_ = 1;

    void persist();

public:
    explicit AppointmentModule(IStorage& storage);
    void setMediator(IClinicMediator* mediator) { mediator_ = mediator; }

    std::shared_ptr<Appointment> book(int patientId, const std::string& doctor, const AppointmentFactory& factory);
    bool complete(int appointmentId);
    bool cancel(int appointmentId);
    std::shared_ptr<Appointment> getById(int appointmentId) const;
    std::unique_ptr<IIterator<std::shared_ptr<Appointment>>> getIterator(const std::string& statusFilter = "") const;
};

// --- Module 3: Billing & Payment ---
class BillingModule {
    IPaymentGateway& gateway_;

public:
    explicit BillingModule(IPaymentGateway& gateway) : gateway_(gateway) {}
    bool processPayment(const Appointment& appt);
};

// --- Module 4: Notification ---
class NotificationModule {
    INotifier& notifier_;

public:
    explicit NotificationModule(INotifier& notifier) : notifier_(notifier) {}
    void notifyPatient(int patientId, const std::string& message);
};

// --- Concrete Mediator ---
class ClinicMediator : public IClinicMediator {
    AppointmentModule& appointments_;
    BillingModule& billing_;
    NotificationModule& notifications_;

public:
    ClinicMediator(AppointmentModule& appointments, BillingModule& billing, NotificationModule& notifications);
    void notify(const std::string& sender, const std::string& event, int appointmentId) override;
};

// --- Module 5: Persistent File Storage (CSV) ---
class CsvFileStorage : public IStorage {
    std::string filename_;

public:
    explicit CsvFileStorage(std::string filename) : filename_(std::move(filename)) {}
    bool saveAppointments(const std::vector<std::shared_ptr<Appointment>>& appointments) override;
    std::vector<std::shared_ptr<Appointment>> loadAppointments() override;
};

// --- Concrete Console Adapters for Production ---
class ConsolePaymentGateway : public IPaymentGateway {
public:
    bool charge(int patientId, double amount) override;
};

class ConsoleNotifier : public INotifier {
public:
    void send(int patientId, const std::string& message) override;
};
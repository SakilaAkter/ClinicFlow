#pragma once
#include "Models.hpp"
#include <memory>
#include <string>
#include <vector>

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool saveAppointments(const std::vector<std::shared_ptr<Appointment>>& appointments) = 0;
    virtual std::vector<std::shared_ptr<Appointment>> loadAppointments() = 0;
};

class IPaymentGateway {
public:
    virtual ~IPaymentGateway() = default;
    virtual bool charge(int patientId, double amount) = 0;
};

class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void send(int patientId, const std::string& message) = 0;
};
#pragma once
#include "Models.hpp"
#include <memory>
#include <string>

class AppointmentFactory {
public:
    virtual ~AppointmentFactory() = default;
    virtual std::shared_ptr<Appointment> create(
        int id, int patientId, const std::string& doctorName, const std::string& status = "BOOKED") const = 0;
};

class RegularAppointmentFactory : public AppointmentFactory {
public:
    std::shared_ptr<Appointment> create(
        int id, int patientId, const std::string& doctorName, const std::string& status = "BOOKED") const override {
        return std::make_shared<RegularAppointment>(id, patientId, doctorName, status);
    }
};

class EmergencyAppointmentFactory : public AppointmentFactory {
public:
    std::shared_ptr<Appointment> create(
        int id, int patientId, const std::string& doctorName, const std::string& status = "BOOKED") const override {
        return std::make_shared<EmergencyAppointment>(id, patientId, doctorName, status);
    }
};
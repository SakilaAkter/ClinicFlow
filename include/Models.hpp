#pragma once
#include <string>

struct Patient {
    int id;
    std::string name;
};

class Appointment {
protected:
    int id_;
    int patientId_;
    std::string doctorName_;
    std::string status_; // "BOOKED", "COMPLETED", "CANCELLED"

public:
    Appointment(int id, int patientId, std::string doctorName, std::string status = "BOOKED")
        : id_(id), patientId_(patientId), doctorName_(std::move(doctorName)), status_(std::move(status)) {}

    virtual ~Appointment() = default;

    int getId() const { return id_; }
    int getPatientId() const { return patientId_; }
    const std::string& getDoctorName() const { return doctorName_; }
    const std::string& getStatus() const { return status_; }
    void setStatus(const std::string& status) { status_ = status; }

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
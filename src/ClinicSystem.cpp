#include "ClinicSystem.hpp"
#include <fstream>
#include <iostream>
#include <sstream>

// --- PatientModule ---
Patient PatientModule::registerPatient(const std::string& name) {
    Patient p{nextId_++, name};
    patients_.push_back(p);
    return p;
}

bool PatientModule::exists(int patientId) const {
    return findById(patientId) != nullptr;
}

const Patient* PatientModule::findById(int patientId) const {
    for (const auto& p : patients_) {
        if (p.id == patientId) return &p;
    }
    return nullptr;
}

// --- AppointmentModule ---
AppointmentModule::AppointmentModule(IStorage& storage) : storage_(storage) {
    auto loaded = storage_.loadAppointments();
    for (const auto& appt : loaded) {
        collection_.add(appt);
        if (appt->getId() >= nextId_) {
            nextId_ = appt->getId() + 1;
        }
    }
}

void AppointmentModule::persist() {
    std::vector<std::shared_ptr<Appointment>> all;
    auto it = collection_.createIterator();
    while (it->hasNext()) {
        all.push_back(it->next());
    }
    storage_.saveAppointments(all);
}

std::shared_ptr<Appointment> AppointmentModule::book(
    int patientId, const std::string& doctor, const AppointmentFactory& factory) {
    auto appt = factory.create(nextId_++, patientId, doctor, "BOOKED");
    collection_.add(appt);
    persist();
    if (mediator_) {
        mediator_->notify("AppointmentModule", "BOOKED", appt->getId());
    }
    return appt;
}

bool AppointmentModule::complete(int appointmentId) {
    auto appt = collection_.findById(appointmentId);
    if (!appt || appt->getStatus() != "BOOKED") return false;
    appt->setStatus("COMPLETED");
    persist();
    if (mediator_) {
        mediator_->notify("AppointmentModule", "COMPLETED", appointmentId);
    }
    return true;
}

bool AppointmentModule::cancel(int appointmentId) {
    auto appt = collection_.findById(appointmentId);
    if (!appt || appt->getStatus() != "BOOKED") return false;
    appt->setStatus("CANCELLED");
    persist();
    if (mediator_) {
        mediator_->notify("AppointmentModule", "CANCELLED", appointmentId);
    }
    return true;
}

std::shared_ptr<Appointment> AppointmentModule::getById(int appointmentId) const {
    return collection_.findById(appointmentId);
}

std::unique_ptr<IIterator<std::shared_ptr<Appointment>>> AppointmentModule::getIterator(
    const std::string& statusFilter) const {
    return collection_.createIterator(statusFilter);
}

// --- BillingModule ---
bool BillingModule::processPayment(const Appointment& appt) {
    return gateway_.charge(appt.getPatientId(), appt.getFee());
}

// --- NotificationModule ---
void NotificationModule::notifyPatient(int patientId, const std::string& message) {
    notifier_.send(patientId, message);
}

// --- ClinicMediator ---
ClinicMediator::ClinicMediator(
    AppointmentModule& appointments, BillingModule& billing, NotificationModule& notifications)
    : appointments_(appointments), billing_(billing), notifications_(notifications) {
    appointments_.setMediator(this);
}

void ClinicMediator::notify(const std::string& sender, const std::string& event, int appointmentId) {
    auto appt = appointments_.getById(appointmentId);
    if (!appt) return;

    if (sender == "AppointmentModule" && event == "BOOKED") {
        notifications_.notifyPatient(
            appt->getPatientId(),
            "Appointment #" + std::to_string(appt->getId()) + " booked with Dr. " + appt->getDoctorName());
    } else if (sender == "AppointmentModule" && event == "COMPLETED") {
        bool paid = billing_.processPayment(*appt);
        std::string msg = paid ? "Payment successful for Appointment #" : "Payment FAILED for Appointment #";
        notifications_.notifyPatient(appt->getPatientId(), msg + std::to_string(appt->getId()));
    } else if (sender == "AppointmentModule" && event == "CANCELLED") {
        notifications_.notifyPatient(
            appt->getPatientId(), "Appointment #" + std::to_string(appt->getId()) + " cancelled.");
    }
}

// --- CsvFileStorage ---
bool CsvFileStorage::saveAppointments(const std::vector<std::shared_ptr<Appointment>>& appointments) {
    std::ofstream out(filename_);
    if (!out.is_open()) return false;
    for (const auto& a : appointments) {
        out << a->getId() << "," << a->getPatientId() << "," << a->getDoctorName()
            << "," << a->getType() << "," << a->getStatus() << "\n";
    }
    return true;
}

std::vector<std::shared_ptr<Appointment>> CsvFileStorage::loadAppointments() {
    std::vector<std::shared_ptr<Appointment>> result;
    std::ifstream in(filename_);
    if (!in.is_open()) return result;

    RegularAppointmentFactory regFactory;
    EmergencyAppointmentFactory emergFactory;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string idStr, pidStr, doctor, type, status;
        if (std::getline(ss, idStr, ',') && std::getline(ss, pidStr, ',') &&
            std::getline(ss, doctor, ',') && std::getline(ss, type, ',') &&
            std::getline(ss, status)) {
            int id = std::stoi(idStr);
            int pid = std::stoi(pidStr);
            if (type == "EMERGENCY") {
                result.push_back(emergFactory.create(id, pid, doctor, status));
            } else {
                result.push_back(regFactory.create(id, pid, doctor, status));
            }
        }
    }
    return result;
}

// --- Console Adapters ---
bool ConsolePaymentGateway::charge(int patientId, double amount) {
    std::cout << "[Billing] Charged Patient #" << patientId << " amount $" << amount << "\n";
    return true;
}

void ConsoleNotifier::send(int patientId, const std::string& message) {
    std::cout << "[SMS/Email to Patient #" << patientId << "] " << message << "\n";
}
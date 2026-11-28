#include "ClinicSystem.hpp"
#include <fstream>
#include <sstream>

// Module 1
Patient PatientModule::registerPatient(const std::string& name) {
    Patient p{nextId_++, name};
    patients_.push_back(p);
    return p;
}

bool PatientModule::exists(int id) const {
    for (const auto& p : patients_) if (p.id == id) return true;
    return false;
}

// Module 2
AppointmentModule::AppointmentModule(IStorage& storage) : storage_(storage) {
    list_ = storage_.load();
    for (const auto& a : list_) if (a->id >= nextId_) nextId_ = a->id + 1;
}

std::shared_ptr<Appointment> AppointmentModule::book(
    int patientId, const std::string& doctor, const AppointmentFactory& factory) {
    auto appt = factory.create(nextId_++, patientId, doctor, "BOOKED");
    list_.push_back(appt);
    storage_.save(list_);
    if (mediator_) mediator_->notify("BOOKED", appt->id);
    return appt;
}

bool AppointmentModule::complete(int appointmentId) {
    auto appt = find(appointmentId);
    if (!appt || appt->status != "BOOKED") return false;
    appt->status = "COMPLETED";
    storage_.save(list_);
    if (mediator_) mediator_->notify("COMPLETED", appointmentId);
    return true;
}

bool AppointmentModule::cancel(int appointmentId) {
    auto appt = find(appointmentId);
    if (!appt || appt->status != "BOOKED") return false;
    appt->status = "CANCELLED";
    storage_.save(list_);
    if (mediator_) mediator_->notify("CANCELLED", appointmentId);
    return true;
}

std::shared_ptr<Appointment> AppointmentModule::find(int appointmentId) const {
    for (const auto& a : list_) if (a->id == appointmentId) return a;
    return nullptr;
}

// Mediator
ClinicMediator::ClinicMediator(AppointmentModule& a, BillingModule& b, NotificationModule& n)
    : appts_(a), billing_(b), notif_(n) {
    appts_.setMediator(this);
}

void ClinicMediator::notify(const std::string& event, int appointmentId) {
    auto appt = appts_.find(appointmentId);
    if (!appt) return;

    if (event == "BOOKED") {
        notif_.alert(appt->patientId, "Booked #" + std::to_string(appt->id));
    } else if (event == "COMPLETED") {
        bool ok = billing_.pay(*appt);
        notif_.alert(appt->patientId, ok ? "Paid #" + std::to_string(appt->id) : "Payment Failed");
    } else if (event == "CANCELLED") {
        notif_.alert(appt->patientId, "Cancelled #" + std::to_string(appt->id));
    }
}

// Module 5
void CsvStorage::save(const std::vector<std::shared_ptr<Appointment>>& list) {
    std::ofstream out(path_);
    for (const auto& a : list) {
        out << a->id << "," << a->patientId << "," << a->doctor << "," << a->getType() << "," << a->status << "\n";
    }
}

std::vector<std::shared_ptr<Appointment>> CsvStorage::load() {
    std::vector<std::shared_ptr<Appointment>> out;
    std::ifstream in(path_);
    RegularFactory reg;
    EmergencyFactory emerg;
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ss(line);
        std::string id, pid, doc, type, st;
        if (std::getline(ss, id, ',') && std::getline(ss, pid, ',') &&
            std::getline(ss, doc, ',') && std::getline(ss, type, ',') && std::getline(ss, st)) {
            out.push_back(type == "EMERGENCY"
                ? emerg.create(std::stoi(id), std::stoi(pid), doc, st)
                : reg.create(std::stoi(id), std::stoi(pid), doc, st));
        }
    }
    return out;
}
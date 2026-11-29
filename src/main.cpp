#include "ClinicSystem.hpp"
#include <iostream>
#include <limits>
#include <string>

int main() {
    CsvFileStorage storage("appointments.csv");
    ConsolePaymentGateway gateway;
    ConsoleNotifier notifier;

    PatientModule patients;
    AppointmentModule appointments(storage);
    BillingModule billing(gateway);
    NotificationModule notifications(notifier);
    ClinicMediator mediator(appointments, billing, notifications);

    RegularAppointmentFactory regularFactory;
    EmergencyAppointmentFactory emergencyFactory;

    int choice = -1;
    while (choice != 0) {
        std::cout << "\n=== CLINICFLOW ===\n"
                  << "1. Register Patient\n"
                  << "2. Book Regular Appointment ($50)\n"
                  << "3. Book Emergency Appointment ($120)\n"
                  << "4. List Active (BOOKED) Appointments\n"
                  << "5. Complete Appointment & Bill\n"
                  << "6. Cancel Appointment\n"
                  << "0. Exit\nChoice: ";

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 1) {
            std::string name;
            std::cout << "Patient name: ";
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::getline(std::cin, name);
            auto p = patients.registerPatient(name);
            std::cout << "Registered Patient ID: " << p.id << "\n";
        } else if (choice == 2 || choice == 3) {
            int pid;
            std::string doc;
            std::cout << "Patient ID: ";
            std::cin >> pid;
            std::cout << "Doctor name: ";
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::getline(std::cin, doc);
            const AppointmentFactory& f = (choice == 2)
                ? static_cast<const AppointmentFactory&>(regularFactory)
                : static_cast<const AppointmentFactory&>(emergencyFactory);
            auto appt = appointments.book(pid, doc, f);
            std::cout << "Booked Appointment #" << appt->getId() << " (" << appt->getType() << ")\n";
        } else if (choice == 4) {
            auto it = appointments.getIterator("BOOKED");
            while (it->hasNext()) {
                auto a = it->next();
                std::cout << "#" << a->getId() << " | Patient " << a->getPatientId()
                          << " | Dr. " << a->getDoctorName() << " | " << a->getType()
                          << " | $" << a->getFee() << "\n";
            }
        } else if (choice == 5) {
            int id;
            std::cout << "Appointment ID to complete: ";
            std::cin >> id;
            if (!appointments.complete(id)) std::cout << "Cannot complete appointment.\n";
        } else if (choice == 6) {
            int id;
            std::cout << "Appointment ID to cancel: ";
            std::cin >> id;
            if (!appointments.cancel(id)) std::cout << "Cannot cancel appointment.\n";
        }
    }
    return 0;
}
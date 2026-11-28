#include "ClinicSystem.hpp"
#include <iostream>

struct ConsoleGateway : IPaymentGateway {
    bool charge(int pid, double amt) override {
        std::cout << "[Paid] Patient #" << pid << ": $" << amt << "\n";
        return true;
    }
};

struct ConsoleNotifier : INotifier {
    void send(int pid, const std::string& msg) override {
        std::cout << "[Notify] Patient #" << pid << ": " << msg << "\n";
    }
};

int main() {
    CsvStorage storage("appointments.csv");
    ConsoleGateway gateway;
    ConsoleNotifier notifier;

    PatientModule patients;
    AppointmentModule appts(storage);
    BillingModule billing(gateway);
    NotificationModule notifications(notifier);
    ClinicMediator mediator(appts, billing, notifications);

    RegularFactory regFactory;
    EmergencyFactory emergFactory;

    int ch = -1;
    while (ch != 0) {
        std::cout << "\n1.Register  2.Book Regular($50)  3.Book Emergency($120)  4.List Booked  5.Complete & Pay  6.Cancel  0.Exit\n> ";
        if (!(std::cin >> ch)) break;

        if (ch == 1) {
            std::string name;
            std::cout << "Name: "; std::cin >> name;
            std::cout << "Patient ID: " << patients.registerPatient(name).id << "\n";
        } else if (ch == 2 || ch == 3) {
            int pid; std::string doc;
            std::cout << "Patient ID & Doctor: "; std::cin >> pid >> doc;
            auto a = appts.book(pid, doc, ch == 2 ? (AppointmentFactory&)regFactory : (AppointmentFactory&)emergFactory);
            std::cout << "Created Appointment #" << a->id << "\n";
        } else if (ch == 4) {
            auto it = appts.iterator("BOOKED");
            while (it.hasNext()) {
                auto a = it.next();
                std::cout << "#" << a->id << " | P:" << a->patientId << " | Dr." << a->doctor << " | $" << a->getFee() << "\n";
            }
        } else if (ch == 5 || ch == 6) {
            int id; std::cout << "Appointment ID: "; std::cin >> id;
            bool ok = (ch == 5) ? appts.complete(id) : appts.cancel(id);
            if (!ok) std::cout << "Invalid ID or status.\n";
        }
    }
}
# ClinicFlow

A modular CLI-based Clinic Appointment & Billing Management System written in C++17 using CMake, GoogleTest/GoogleMock, GitHub Actions CI, and Cppcheck.

Status: Production Release (v2.0)

## Design Patterns Used

1. **Factory Method (Creational):** `AppointmentFactory` creates `RegularAppointment` ($50) and `EmergencyAppointment` ($120).
2. **Iterator (Behavioral):** `StatusFilterIterator` traverses `AppointmentCollection` with optional status filtering (`BOOKED`, `COMPLETED`, `CANCELLED`).
3. **Mediator (Behavioral):** `ClinicMediator` decouples `AppointmentModule`, `BillingModule`, and `NotificationModule`.

## Build & Run

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

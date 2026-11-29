#include "ClinicSystem.hpp"
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::Return;

class MockStorage : public IStorage {
public:
    MOCK_METHOD(bool, saveAppointments, (const std::vector<std::shared_ptr<Appointment>>&), (override));
    MOCK_METHOD(std::vector<std::shared_ptr<Appointment>>, loadAppointments, (), (override));
};

class MockPaymentGateway : public IPaymentGateway {
public:
    MOCK_METHOD(bool, charge, (int patientId, double amount), (override));
};

class MockNotifier : public INotifier {
public:
    MOCK_METHOD(void, send, (int patientId, const std::string& message), (override));
};

// 1. Test Factory Method
TEST(FactoryMethodTest, CreatesCorrectTypesAndFees) {
    RegularAppointmentFactory reg;
    EmergencyAppointmentFactory emerg;

    auto a1 = reg.create(1, 10, "Smith");
    auto a2 = emerg.create(2, 11, "Adams");

    EXPECT_EQ(a1->getType(), "REGULAR");
    EXPECT_DOUBLE_EQ(a1->getFee(), 50.0);
    EXPECT_EQ(a2->getType(), "EMERGENCY");
    EXPECT_DOUBLE_EQ(a2->getFee(), 120.0);
}

// 2. Test Iterator (Filtering by Status)
TEST(IteratorTest, FiltersOnlyBookedAppointments) {
    AppointmentCollection col;
    RegularAppointmentFactory reg;
    col.add(reg.create(1, 10, "A", "BOOKED"));
    col.add(reg.create(2, 11, "B", "CANCELLED"));
    col.add(reg.create(3, 12, "C", "BOOKED"));

    auto it = col.createIterator("BOOKED");
    ASSERT_TRUE(it->hasNext());
    EXPECT_EQ(it->next()->getId(), 1);
    ASSERT_TRUE(it->hasNext());
    EXPECT_EQ(it->next()->getId(), 3);
    EXPECT_FALSE(it->hasNext());
}

// 3. Test Mediator + Mocks (Booking & Completion triggers Billing + Notification)
TEST(MediatorWorkflowTest, CompleteAppointmentTriggersPaymentAndNotification) {
    NiceMock<MockStorage> mockStorage;
    MockPaymentGateway mockGateway;
    MockNotifier mockNotifier;

    ON_CALL(mockStorage, loadAppointments()).WillByDefault(Return(std::vector<std::shared_ptr<Appointment>>{}));
    EXPECT_CALL(mockStorage, saveAppointments(_)).Times(2).WillRepeatedly(Return(true));

    // Expect booking notification, then charge $120, then payment success notification
    EXPECT_CALL(mockNotifier, send(42, HasSubstr("booked")));
    EXPECT_CALL(mockGateway, charge(42, 120.0)).WillOnce(Return(true));
    EXPECT_CALL(mockNotifier, send(42, HasSubstr("Payment successful")));

    AppointmentModule apptMod(mockStorage);
    BillingModule billMod(mockGateway);
    NotificationModule notifMod(mockNotifier);
    ClinicMediator mediator(apptMod, billMod, notifMod);

    EmergencyAppointmentFactory emerg;
    auto appt = apptMod.book(42, "House", emerg);
    EXPECT_TRUE(apptMod.complete(appt->getId()));
}

// 4. Test Patient Module
TEST(PatientModuleTest, RegistersAndFindsPatients) {
    PatientModule patients;
    auto p = patients.registerPatient("Alice");
    EXPECT_TRUE(patients.exists(p.id));
    EXPECT_EQ(patients.findById(p.id)->name, "Alice");
    EXPECT_FALSE(patients.exists(999));
}
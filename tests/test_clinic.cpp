#include "ClinicSystem.hpp"
#include <gmock/gmock.h>
#include <gtest/gtest.h>

using ::testing::_;
using ::testing::HasSubstr;
using ::testing::NiceMock;
using ::testing::Return;

class MockStorage : public IStorage {
public:
    MOCK_METHOD(void, save, (const std::vector<std::shared_ptr<Appointment>>&), (override));
    MOCK_METHOD(std::vector<std::shared_ptr<Appointment>>, load, (), (override));
};

class MockGateway : public IPaymentGateway {
public:
    MOCK_METHOD(bool, charge, (int, double), (override));
};

class MockNotifier : public INotifier {
public:
    MOCK_METHOD(void, send, (int, const std::string&), (override));
};

TEST(ClinicTests, FactoryCreatesRegularAndEmergency) {
    RegularFactory reg;
    EmergencyFactory emerg;
    EXPECT_DOUBLE_EQ(reg.create(1, 10, "Ali")->getFee(), 50.0);
    EXPECT_DOUBLE_EQ(emerg.create(2, 10, "Sara")->getFee(), 120.0);
}

TEST(ClinicTests, IteratorFiltersBookedOnly) {
    RegularFactory reg;
    std::vector<std::shared_ptr<Appointment>> items = {
        reg.create(1, 10, "A", "BOOKED"),
        reg.create(2, 10, "B", "CANCELLED"),
        reg.create(3, 10, "C", "BOOKED")
    };
    StatusIterator it(items, "BOOKED");
    ASSERT_TRUE(it.hasNext());
    EXPECT_EQ(it.next()->id, 1);
    ASSERT_TRUE(it.hasNext());
    EXPECT_EQ(it.next()->id, 3);
    EXPECT_FALSE(it.hasNext());
}

TEST(ClinicTests, MediatorTriggersBillingAndNotificationWithMocks) {
    NiceMock<MockStorage> storage;
    MockGateway gateway;
    MockNotifier notifier;

    EXPECT_CALL(notifier, send(7, HasSubstr("Booked")));
    EXPECT_CALL(gateway, charge(7, 120.0)).WillOnce(Return(true));
    EXPECT_CALL(notifier, send(7, HasSubstr("Paid")));

    AppointmentModule appts(storage);
    BillingModule billing(gateway);
    NotificationModule notifications(notifier);
    ClinicMediator mediator(appts, billing, notifications);

    EmergencyFactory emerg;
    auto a = appts.book(7, "Khan", emerg);
    EXPECT_TRUE(appts.complete(a->id));
}

TEST(ClinicTests, PatientRegistrationAndLookup) {
    PatientModule pm;
    auto p = pm.registerPatient("Nadia");
    EXPECT_TRUE(pm.exists(p.id));
    EXPECT_FALSE(pm.exists(99));
}
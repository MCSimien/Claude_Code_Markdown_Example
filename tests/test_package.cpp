#include <gtest/gtest.h>
#include "package.hpp"
#include <thread>

using namespace package_flow;

class PackageTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create a test package
        test_package = Package{
            "PKG001",
            "Test Item",
            "Test Company",
            "customer@example.com",
            PackageStatus::Labeled
        };
    }

    Package test_package;
};

// Test status to string conversion
TEST_F(PackageTest, StatusToString) {
    EXPECT_EQ(to_string(PackageStatus::Labeled), "Labeled");
    EXPECT_EQ(to_string(PackageStatus::InRoute), "InRoute");
    EXPECT_EQ(to_string(PackageStatus::Delivered), "Delivered");
    EXPECT_EQ(to_string(PackageStatus::Received), "Received");
    EXPECT_EQ(to_string(PackageStatus::Missing), "Missing");
    EXPECT_EQ(to_string(PackageStatus::Incorrect), "Incorrect");
}

// Test string to status conversion
TEST_F(PackageTest, StatusFromString) {
    EXPECT_EQ(status_from_string("Labeled"), PackageStatus::Labeled);
    EXPECT_EQ(status_from_string("labeled"), PackageStatus::Labeled);
    EXPECT_EQ(status_from_string("LABELED"), PackageStatus::Labeled);
    EXPECT_EQ(status_from_string("InRoute"), PackageStatus::InRoute);
    EXPECT_EQ(status_from_string("Delivered"), PackageStatus::Delivered);
    EXPECT_EQ(status_from_string("Received"), PackageStatus::Received);
    EXPECT_EQ(status_from_string("Missing"), PackageStatus::Missing);
    EXPECT_EQ(status_from_string("Incorrect"), PackageStatus::Incorrect);

    // Test invalid status
    EXPECT_FALSE(status_from_string("InvalidStatus").has_value());
}

// Test package construction
TEST_F(PackageTest, Construction) {
    EXPECT_EQ(test_package.id, "PKG001");
    EXPECT_EQ(test_package.description, "Test Item");
    EXPECT_EQ(test_package.company, "Test Company");
    EXPECT_EQ(test_package.customer_email, "customer@example.com");
    EXPECT_EQ(test_package.status, PackageStatus::Labeled);
    EXPECT_TRUE(test_package.notes.empty());
}

// Test status update
TEST_F(PackageTest, UpdateStatus) {
    const auto before = test_package.last_updated;

    // Small delay to ensure timestamp changes
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    test_package.update_status(PackageStatus::InRoute, "Package picked up");

    EXPECT_EQ(test_package.status, PackageStatus::InRoute);
    EXPECT_EQ(test_package.notes, "Package picked up");
    EXPECT_GT(test_package.last_updated, before);
}

// Test terminal state detection
TEST_F(PackageTest, IsTerminalState) {
    test_package.status = PackageStatus::Labeled;
    EXPECT_FALSE(test_package.is_terminal_state());

    test_package.status = PackageStatus::InRoute;
    EXPECT_FALSE(test_package.is_terminal_state());

    test_package.status = PackageStatus::Delivered;
    EXPECT_FALSE(test_package.is_terminal_state());

    test_package.status = PackageStatus::Received;
    EXPECT_TRUE(test_package.is_terminal_state());

    test_package.status = PackageStatus::Missing;
    EXPECT_TRUE(test_package.is_terminal_state());

    test_package.status = PackageStatus::Incorrect;
    EXPECT_TRUE(test_package.is_terminal_state());
}

// Test recently delivered detection
TEST_F(PackageTest, IsRecentlyDelivered) {
    // Not delivered
    test_package.status = PackageStatus::InRoute;
    EXPECT_FALSE(test_package.is_recently_delivered(std::chrono::minutes{5}));

    // Delivered just now
    test_package.status = PackageStatus::Delivered;
    test_package.last_updated = std::chrono::system_clock::now();
    EXPECT_TRUE(test_package.is_recently_delivered(std::chrono::minutes{5}));

    // Delivered long ago
    test_package.last_updated = std::chrono::system_clock::now() - std::chrono::hours{1};
    EXPECT_FALSE(test_package.is_recently_delivered(std::chrono::minutes{5}));
}

// Test copy semantics
TEST_F(PackageTest, CopySemantics) {
    Package copy = test_package;
    EXPECT_EQ(copy.id, test_package.id);
    EXPECT_EQ(copy.description, test_package.description);
    EXPECT_EQ(copy.status, test_package.status);
}

// Test move semantics
TEST_F(PackageTest, MoveSemantics) {
    Package original = test_package;
    Package moved = std::move(test_package);
    EXPECT_EQ(moved.id, original.id);
    EXPECT_EQ(moved.description, original.description);
    EXPECT_EQ(moved.status, original.status);
}

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "package_manager.hpp"

using namespace package_flow;
using ::testing::Return;
using ::testing::_;

// Mock CSV Parser for testing
class MockCsvParser : public ICsvParser {
public:
    MOCK_METHOD((Result<std::vector<Package>, CsvError>), parse,
                (const std::filesystem::path&), (override));
    MOCK_METHOD((Result<void, CsvError>), write,
                (const std::filesystem::path&, const std::vector<Package>&), (override));
};

class PackageManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test packages
        test_packages_.emplace_back("PKG001", "Laptop", "TechCorp",
                                   "customer@example.com", PackageStatus::Labeled);
        test_packages_.emplace_back("PKG002", "Mouse", "TechCorp",
                                   "customer@example.com", PackageStatus::InRoute);
        test_packages_.emplace_back("PKG003", "Keyboard", "TechCorp",
                                   "customer@example.com", PackageStatus::Delivered);
    }

    std::vector<Package> test_packages_;
};

// Test loading packages successfully
TEST_F(PackageManagerTest, LoadPackagesSuccess) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());
    EXPECT_EQ(manager.get_all_packages().size(), 3);
}

// Test loading packages with error
TEST_F(PackageManagerTest, LoadPackagesError) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(Result<std::vector<Package>, CsvError>::Error{CsvError::FileNotFound}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_FALSE(manager.load_packages());
    EXPECT_FALSE(manager.get_last_error().empty());
}

// Test getting a specific package
TEST_F(PackageManagerTest, GetPackage) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    auto package = manager.get_package("PKG001");
    ASSERT_TRUE(package.has_value());
    EXPECT_EQ(package->id, "PKG001");
    EXPECT_EQ(package->description, "Laptop");

    auto not_found = manager.get_package("NONEXISTENT");
    EXPECT_FALSE(not_found.has_value());
}

// Test getting all packages
TEST_F(PackageManagerTest, GetAllPackages) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    const auto& packages = manager.get_all_packages();
    EXPECT_EQ(packages.size(), 3);
}

// Test getting packages by status
TEST_F(PackageManagerTest, GetPackagesByStatus) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    auto labeled = manager.get_packages_by_status(PackageStatus::Labeled);
    EXPECT_EQ(labeled.size(), 1);
    EXPECT_EQ(labeled[0].id, "PKG001");

    auto delivered = manager.get_packages_by_status(PackageStatus::Delivered);
    EXPECT_EQ(delivered.size(), 1);
    EXPECT_EQ(delivered[0].id, "PKG003");
}

// Test marking package as received
TEST_F(PackageManagerTest, MarkAsReceived) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    EXPECT_CALL(*mock_parser, write(_, _))
        .WillOnce(Return(Result<void, CsvError>{}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_TRUE(manager.mark_as_received("PKG003"));

    auto package = manager.get_package("PKG003");
    ASSERT_TRUE(package.has_value());
    EXPECT_EQ(package->status, PackageStatus::Received);
}

// Test marking non-delivered package as received fails
TEST_F(PackageManagerTest, MarkAsReceivedNotDelivered) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_FALSE(manager.mark_as_received("PKG001")); // Labeled, not delivered
}

// Test marking package as missing
TEST_F(PackageManagerTest, MarkAsMissing) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    EXPECT_CALL(*mock_parser, write(_, _))
        .WillOnce(Return(Result<void, CsvError>{}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_TRUE(manager.mark_as_missing("PKG003", "Package not found at delivery location"));

    auto package = manager.get_package("PKG003");
    ASSERT_TRUE(package.has_value());
    EXPECT_EQ(package->status, PackageStatus::Missing);
    EXPECT_EQ(package->notes, "Package not found at delivery location");
}

// Test marking package as incorrect
TEST_F(PackageManagerTest, MarkAsIncorrect) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    EXPECT_CALL(*mock_parser, write(_, _))
        .WillOnce(Return(Result<void, CsvError>{}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_TRUE(manager.mark_as_incorrect("PKG003", "Wrong color received"));

    auto package = manager.get_package("PKG003");
    ASSERT_TRUE(package.has_value());
    EXPECT_EQ(package->status, PackageStatus::Incorrect);
    EXPECT_EQ(package->notes, "Wrong color received");
}

// Test getting newly delivered packages
TEST_F(PackageManagerTest, GetNewlyDeliveredPackages) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    auto newly_delivered = manager.get_newly_delivered_packages();
    EXPECT_EQ(newly_delivered.size(), 1);
    EXPECT_EQ(newly_delivered[0].id, "PKG003");

    // Mark as notified
    manager.mark_as_notified({"PKG003"});

    // Should return empty now
    newly_delivered = manager.get_newly_delivered_packages();
    EXPECT_EQ(newly_delivered.size(), 0);
}

// Test saving packages
TEST_F(PackageManagerTest, SavePackages) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    EXPECT_CALL(*mock_parser, write(_, _))
        .WillOnce(Return(Result<void, CsvError>{}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_TRUE(manager.save_packages());
}

// Test saving packages with error
TEST_F(PackageManagerTest, SavePackagesError) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    EXPECT_CALL(*mock_parser, write(_, _))
        .WillOnce(Return(Result<void, CsvError>::Error{CsvError::FileNotFound}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_FALSE(manager.save_packages());
    EXPECT_FALSE(manager.get_last_error().empty());
}

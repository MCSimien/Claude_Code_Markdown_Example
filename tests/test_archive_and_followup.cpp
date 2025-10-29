#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "package_manager.hpp"

using namespace package_flow;
using ::testing::Return;
using ::testing::_;
using ::testing::AtLeast;

// Mock CSV Parser for testing
class MockCsvParser : public ICsvParser {
public:
    MOCK_METHOD((Result<std::vector<Package>, CsvError>), parse,
                (const std::filesystem::path&), (override));
    MOCK_METHOD((Result<void, CsvError>), write,
                (const std::filesystem::path&, const std::vector<Package>&), (override));
};

class ArchiveAndFollowupTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test packages with various statuses
        test_packages_.emplace_back("PKG001", "Laptop", "TechCorp",
                                   "customer@example.com", PackageStatus::InRoute);
        test_packages_.emplace_back("PKG002", "Mouse", "TechCorp",
                                   "customer@example.com", PackageStatus::Received);
        test_packages_.emplace_back("PKG003", "Keyboard", "TechCorp",
                                   "customer@example.com", PackageStatus::Received);
        test_packages_.emplace_back("PKG004", "Monitor", "TechCorp",
                                   "customer@example.com", PackageStatus::Missing);
        test_packages_.emplace_back("PKG005", "Headphones", "TechCorp",
                                   "customer@example.com", PackageStatus::Incorrect);
    }

    std::vector<Package> test_packages_;
};

// Test archiving received packages
TEST_F(ArchiveAndFollowupTest, ArchiveReceivedPackages) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));
    // Expect write for archive file and then for updated active packages
    EXPECT_CALL(*mock_parser, write(_, _))
        .Times(AtLeast(1))
        .WillRepeatedly(Return(Result<void, CsvError>{}));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    // Should have 2 received packages
    auto received = manager.get_packages_by_status(PackageStatus::Received);
    EXPECT_EQ(received.size(), 2);

    EXPECT_TRUE(manager.archive_received_packages("archive.csv"));

    // Should have 3 packages left (InRoute, Missing, Incorrect)
    EXPECT_EQ(manager.get_all_packages().size(), 3);
}

// Test archiving with no received packages
TEST_F(ArchiveAndFollowupTest, ArchiveNoReceivedPackages) {
    std::vector<Package> packages;
    packages.emplace_back("PKG001", "Laptop", "TechCorp",
                         "customer@example.com", PackageStatus::InRoute);

    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(packages));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_FALSE(manager.archive_received_packages("archive.csv"));
    EXPECT_FALSE(manager.get_last_error().empty());
}

// Test getting packages needing follow-up
TEST_F(ArchiveAndFollowupTest, GetPackagesNeedingFollowup) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    auto followup = manager.get_packages_needing_followup();
    EXPECT_EQ(followup.size(), 2); // Missing and Incorrect

    // Verify they are the correct packages
    EXPECT_TRUE(std::ranges::any_of(followup,
        [](const Package& p) { return p.status == PackageStatus::Missing; }));
    EXPECT_TRUE(std::ranges::any_of(followup,
        [](const Package& p) { return p.status == PackageStatus::Incorrect; }));
}

// Test follow-up count
TEST_F(ArchiveAndFollowupTest, GetFollowupCount) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_EQ(manager.get_followup_count(), 2);
}

// Test follow-up count with no issues
TEST_F(ArchiveAndFollowupTest, GetFollowupCountNone) {
    std::vector<Package> packages;
    packages.emplace_back("PKG001", "Laptop", "TechCorp",
                         "customer@example.com", PackageStatus::Delivered);
    packages.emplace_back("PKG002", "Mouse", "TechCorp",
                         "customer@example.com", PackageStatus::Received);

    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(packages));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    EXPECT_EQ(manager.get_followup_count(), 0);
    EXPECT_TRUE(manager.get_packages_needing_followup().empty());
}

// Test that only Missing and Incorrect packages are returned
TEST_F(ArchiveAndFollowupTest, FollowupOnlyMissingAndIncorrect) {
    auto mock_parser = std::make_unique<MockCsvParser>();
    EXPECT_CALL(*mock_parser, parse(_))
        .WillOnce(Return(test_packages_));

    PackageManager manager{std::move(mock_parser), "test.csv"};
    EXPECT_TRUE(manager.load_packages());

    auto followup = manager.get_packages_needing_followup();

    // Verify no other statuses are included
    for (const auto& package : followup) {
        EXPECT_TRUE(package.status == PackageStatus::Missing ||
                   package.status == PackageStatus::Incorrect);
    }
}

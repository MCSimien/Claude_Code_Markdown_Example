#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "csv_parser.hpp"
#include <fstream>
#include <filesystem>

using namespace package_flow;

class CsvParserTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create a test directory
        test_dir_ = std::filesystem::temp_directory_path() / "package_flow_test";
        std::filesystem::create_directories(test_dir_);
    }

    void TearDown() override {
        // Clean up test directory
        std::filesystem::remove_all(test_dir_);
    }

    void create_test_csv(const std::string& filename, const std::string& content) {
        std::ofstream file{test_dir_ / filename};
        file << content;
    }

    std::filesystem::path test_dir_;
    CsvParser parser_;
};

// Test parsing valid CSV
TEST_F(CsvParserTest, ParseValidCsv) {
    const std::string csv_content =
        "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n"
        "PKG001,Laptop,TechCorp,customer@example.com,Labeled,1234567890,\n"
        "PKG002,Mouse,TechCorp,customer@example.com,InRoute,1234567900,On the way\n";

    create_test_csv("valid.csv", csv_content);

    auto result = parser_.parse(test_dir_ / "valid.csv");
    ASSERT_TRUE(result);

    const auto& packages = *result;
    EXPECT_EQ(packages.size(), 2);

    EXPECT_EQ(packages[0].id, "PKG001");
    EXPECT_EQ(packages[0].description, "Laptop");
    EXPECT_EQ(packages[0].company, "TechCorp");
    EXPECT_EQ(packages[0].customer_email, "customer@example.com");
    EXPECT_EQ(packages[0].status, PackageStatus::Labeled);

    EXPECT_EQ(packages[1].id, "PKG002");
    EXPECT_EQ(packages[1].status, PackageStatus::InRoute);
    EXPECT_EQ(packages[1].notes, "On the way");
}

// Test parsing CSV with quoted fields
TEST_F(CsvParserTest, ParseCsvWithQuotedFields) {
    const std::string csv_content =
        "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n"
        "PKG001,\"Laptop, with charger\",TechCorp,customer@example.com,Labeled,1234567890,\n"
        "PKG002,Mouse,\"Tech, Corp\",customer@example.com,InRoute,1234567900,\"Note with, comma\"\n";

    create_test_csv("quoted.csv", csv_content);

    auto result = parser_.parse(test_dir_ / "quoted.csv");
    ASSERT_TRUE(result);

    const auto& packages = *result;
    EXPECT_EQ(packages.size(), 2);

    EXPECT_EQ(packages[0].description, "Laptop, with charger");
    EXPECT_EQ(packages[1].company, "Tech, Corp");
    EXPECT_EQ(packages[1].notes, "Note with, comma");
}

// Test parsing CSV with escaped quotes
TEST_F(CsvParserTest, ParseCsvWithEscapedQuotes) {
    const std::string csv_content =
        "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n"
        "PKG001,\"A \"\"quoted\"\" item\",TechCorp,customer@example.com,Labeled,1234567890,\n";

    create_test_csv("escaped.csv", csv_content);

    auto result = parser_.parse(test_dir_ / "escaped.csv");
    ASSERT_TRUE(result);

    const auto& packages = *result;
    EXPECT_EQ(packages.size(), 1);
    EXPECT_EQ(packages[0].description, "A \"quoted\" item");
}

// Test parsing non-existent file
TEST_F(CsvParserTest, ParseNonExistentFile) {
    auto result = parser_.parse(test_dir_ / "nonexistent.csv");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error(), CsvError::FileNotFound);
}

// Test parsing empty file
TEST_F(CsvParserTest, ParseEmptyFile) {
    create_test_csv("empty.csv", "");

    auto result = parser_.parse(test_dir_ / "empty.csv");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error(), CsvError::InvalidFormat);
}

// Test parsing file with invalid data
TEST_F(CsvParserTest, ParseInvalidData) {
    const std::string csv_content =
        "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n"
        "PKG001,Laptop,TechCorp,customer@example.com,InvalidStatus,1234567890,\n";

    create_test_csv("invalid_status.csv", csv_content);

    auto result = parser_.parse(test_dir_ / "invalid_status.csv");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error(), CsvError::InvalidData);
}

// Test parsing file with missing columns
TEST_F(CsvParserTest, ParseMissingColumns) {
    const std::string csv_content =
        "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n"
        "PKG001,Laptop\n";

    create_test_csv("missing_columns.csv", csv_content);

    auto result = parser_.parse(test_dir_ / "missing_columns.csv");
    ASSERT_FALSE(result);
    EXPECT_EQ(result.error(), CsvError::InvalidData);
}

// Test writing CSV
TEST_F(CsvParserTest, WriteCsv) {
    std::vector<Package> packages;
    packages.emplace_back("PKG001", "Laptop", "TechCorp", "customer@example.com",
                         PackageStatus::Labeled);
    packages.emplace_back("PKG002", "Mouse", "TechCorp", "customer@example.com",
                         PackageStatus::Delivered);

    const auto csv_path = test_dir_ / "output.csv";
    auto write_result = parser_.write(csv_path, packages);
    ASSERT_TRUE(write_result);

    // Read back and verify
    auto read_result = parser_.parse(csv_path);
    ASSERT_TRUE(read_result);

    const auto& read_packages = *read_result;
    EXPECT_EQ(read_packages.size(), 2);
    EXPECT_EQ(read_packages[0].id, "PKG001");
    EXPECT_EQ(read_packages[1].id, "PKG002");
}

// Test writing CSV with special characters
TEST_F(CsvParserTest, WriteCsvWithSpecialCharacters) {
    std::vector<Package> packages;
    Package pkg{"PKG001", "Laptop, with charger", "Tech, Corp",
                "customer@example.com", PackageStatus::Labeled};
    pkg.notes = "Note with, comma and \"quotes\"";
    packages.push_back(pkg);

    const auto csv_path = test_dir_ / "output_special.csv";
    auto write_result = parser_.write(csv_path, packages);
    ASSERT_TRUE(write_result);

    // Read back and verify
    auto read_result = parser_.parse(csv_path);
    ASSERT_TRUE(read_result);

    const auto& read_packages = *read_result;
    EXPECT_EQ(read_packages.size(), 1);
    EXPECT_EQ(read_packages[0].description, "Laptop, with charger");
    EXPECT_EQ(read_packages[0].company, "Tech, Corp");
    EXPECT_EQ(read_packages[0].notes, "Note with, comma and \"quotes\"");
}

// Test error string conversion
TEST_F(CsvParserTest, ErrorToString) {
    EXPECT_EQ(to_string(CsvError::FileNotFound), "File not found");
    EXPECT_EQ(to_string(CsvError::InvalidFormat), "Invalid CSV format");
    EXPECT_EQ(to_string(CsvError::MissingColumns), "Missing required columns");
    EXPECT_EQ(to_string(CsvError::InvalidData), "Invalid data in CSV");
}

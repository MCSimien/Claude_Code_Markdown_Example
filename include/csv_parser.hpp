#pragma once

#include "package.hpp"
#include "result.hpp"
#include <vector>
#include <string>
#include <filesystem>

namespace package_flow {

// Error types for CSV parsing
enum class CsvError {
    FileNotFound,
    InvalidFormat,
    MissingColumns,
    InvalidData
};

// Convert error to string for display
[[nodiscard]] std::string to_string(CsvError error);

// CSV Parser interface for dependency injection
class ICsvParser {
public:
    virtual ~ICsvParser() = default;

    // Parse CSV file and return packages or error
    [[nodiscard]] virtual Result<std::vector<Package>, CsvError>
        parse(const std::filesystem::path& file_path) = 0;

    // Write packages back to CSV file
    [[nodiscard]] virtual Result<void, CsvError>
        write(const std::filesystem::path& file_path,
              const std::vector<Package>& packages) = 0;
};

// Concrete CSV Parser implementation
class CsvParser : public ICsvParser {
public:
    CsvParser() = default;

    // Disable copy, enable move
    CsvParser(const CsvParser&) = delete;
    CsvParser& operator=(const CsvParser&) = delete;
    CsvParser(CsvParser&&) noexcept = default;
    CsvParser& operator=(CsvParser&&) noexcept = default;
    ~CsvParser() override = default;

    [[nodiscard]] Result<std::vector<Package>, CsvError>
        parse(const std::filesystem::path& file_path) override;

    [[nodiscard]] Result<void, CsvError>
        write(const std::filesystem::path& file_path,
              const std::vector<Package>& packages) override;

private:
    [[nodiscard]] static std::vector<std::string> split_csv_line(std::string_view line);
    [[nodiscard]] static std::string escape_csv_field(std::string_view field);
};

} // namespace package_flow

#include "csv_parser.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace package_flow {

std::string to_string(CsvError error) {
    switch (error) {
        case CsvError::FileNotFound:   return "File not found";
        case CsvError::InvalidFormat:  return "Invalid CSV format";
        case CsvError::MissingColumns: return "Missing required columns";
        case CsvError::InvalidData:    return "Invalid data in CSV";
    }
    return "Unknown error";
}

std::vector<std::string> CsvParser::split_csv_line(std::string_view line) {
    std::vector<std::string> fields;
    std::string current_field;
    bool in_quotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];

        if (c == '"') {
            // Handle escaped quotes
            if (in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
                current_field += '"';
                ++i; // Skip next quote
            } else {
                in_quotes = !in_quotes;
            }
        } else if (c == ',' && !in_quotes) {
            fields.push_back(current_field);
            current_field.clear();
        } else {
            current_field += c;
        }
    }

    fields.push_back(current_field);
    return fields;
}

std::string CsvParser::escape_csv_field(std::string_view field) {
    // Check if field needs quoting
    const bool needs_quotes = field.find(',') != std::string_view::npos ||
                             field.find('"') != std::string_view::npos ||
                             field.find('\n') != std::string_view::npos;

    if (!needs_quotes) {
        return std::string{field};
    }

    std::string result = "\"";
    for (char c : field) {
        if (c == '"') {
            result += "\"\""; // Escape quotes
        } else {
            result += c;
        }
    }
    result += "\"";
    return result;
}

Result<std::vector<Package>, CsvError>
CsvParser::parse(const std::filesystem::path& file_path) {
    std::ifstream file{file_path};
    if (!file.is_open()) {
        return Result<std::vector<Package>, CsvError>::Error{CsvError::FileNotFound};
    }

    std::vector<Package> packages;
    std::string line;

    // Read header
    if (!std::getline(file, line)) {
        return Result<std::vector<Package>, CsvError>::Error{CsvError::InvalidFormat};
    }

    const auto headers = split_csv_line(line);
    if (headers.size() < 5) {
        return Result<std::vector<Package>, CsvError>::Error{CsvError::MissingColumns};
    }

    // Expected headers: ID, Description, Company, CustomerEmail, Status, LastUpdated, Notes
    // Parse data rows
    while (std::getline(file, line)) {

        if (line.empty()) {
            continue; // Skip empty lines
        }

        const auto fields = split_csv_line(line);
        if (fields.size() < 5) {
            return Result<std::vector<Package>, CsvError>::Error{CsvError::InvalidData};
        }

        // Parse status
        const auto status = status_from_string(fields[4]);
        if (!status) {
            return Result<std::vector<Package>, CsvError>::Error{CsvError::InvalidData};
        }

        Package package{fields[0], fields[1], fields[2], fields[3], *status};

        // Parse optional timestamp (field 5)
        if (fields.size() > 5 && !fields[5].empty()) {
            // For simplicity, we'll use current time if parsing fails
            // In production, use proper time parsing
            try {
                const auto timestamp = std::stoll(fields[5]);
                package.last_updated = std::chrono::system_clock::time_point{
                    std::chrono::seconds{timestamp}};
            } catch (...) {
                // Use current time if parsing fails
            }
        }

        // Parse optional notes (field 6)
        if (fields.size() > 6) {
            package.notes = fields[6];
        }

        packages.push_back(std::move(package));
    }

    return packages;
}

Result<void, CsvError>
CsvParser::write(const std::filesystem::path& file_path,
                 const std::vector<Package>& packages) {
    std::ofstream file{file_path};
    if (!file.is_open()) {
        return Result<void, CsvError>::Error{CsvError::FileNotFound};
    }

    // Write header
    file << "ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes\n";

    // Write data
    for (const auto& package : packages) {
        file << escape_csv_field(package.id) << ","
             << escape_csv_field(package.description) << ","
             << escape_csv_field(package.company) << ","
             << escape_csv_field(package.customer_email) << ","
             << escape_csv_field(to_string(package.status)) << ","
             << std::chrono::duration_cast<std::chrono::seconds>(
                    package.last_updated.time_since_epoch()).count() << ","
             << escape_csv_field(package.notes) << "\n";
    }

    return {};
}

} // namespace package_flow

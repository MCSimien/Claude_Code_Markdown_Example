#pragma once

#include "package.hpp"
#include "csv_parser.hpp"
#include <vector>
#include <string>
#include <optional>
#include <memory>
#include <filesystem>

namespace package_flow {

// Package Manager for tracking and updating package statuses
class PackageManager {
public:
    // Constructor with dependency injection for CSV parser
    explicit PackageManager(std::unique_ptr<ICsvParser> parser,
                           const std::filesystem::path& csv_path);

    // Load packages from CSV
    [[nodiscard]] bool load_packages();

    // Save packages back to CSV
    [[nodiscard]] bool save_packages();

    // Get current status of a specific package
    [[nodiscard]] std::optional<Package> get_package(std::string_view id) const;

    // Get all packages
    [[nodiscard]] const std::vector<Package>& get_all_packages() const noexcept;

    // Get packages by status
    [[nodiscard]] std::vector<Package> get_packages_by_status(PackageStatus status) const;

    // Mark package as received
    [[nodiscard]] bool mark_as_received(std::string_view id);

    // Mark package as missing with notes
    [[nodiscard]] bool mark_as_missing(std::string_view id, std::string_view notes);

    // Mark package as incorrect with explanation
    [[nodiscard]] bool mark_as_incorrect(std::string_view id, std::string_view explanation);

    // Get newly delivered packages (not yet notified)
    [[nodiscard]] std::vector<Package> get_newly_delivered_packages();

    // Mark packages as notified
    void mark_as_notified(const std::vector<std::string>& package_ids);

    // Get last error message
    [[nodiscard]] const std::string& get_last_error() const noexcept;

    // Archive received packages to a separate file
    [[nodiscard]] bool archive_received_packages(const std::filesystem::path& archive_path);

    // Get packages that need follow-up (missing or incorrect)
    [[nodiscard]] std::vector<Package> get_packages_needing_followup() const;

    // Get reminder count for packages needing follow-up
    [[nodiscard]] size_t get_followup_count() const;

private:
    std::unique_ptr<ICsvParser> csv_parser_;
    std::filesystem::path csv_path_;
    std::vector<Package> packages_;
    std::vector<std::string> notified_ids_; // Track which packages have been notified
    std::string last_error_;

    // Find package by ID (internal helper)
    [[nodiscard]] std::vector<Package>::iterator find_package(std::string_view id);
};

} // namespace package_flow

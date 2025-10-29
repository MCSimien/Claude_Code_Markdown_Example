#pragma once

#include <string>
#include <chrono>
#include <optional>

namespace package_flow {

// Package status enum following CPP Core Guidelines
enum class PackageStatus {
    Labeled,
    InRoute,
    Delivered,
    Received,
    Missing,
    Incorrect
};

// Convert status to string for display
[[nodiscard]] std::string to_string(PackageStatus status);

// Convert string to status for parsing
[[nodiscard]] std::optional<PackageStatus> status_from_string(std::string_view str);

// Package data structure
struct Package {
    std::string id;
    std::string description;
    std::string company;
    std::string customer_email;
    PackageStatus status;
    std::chrono::system_clock::time_point last_updated;
    std::string notes;

    // Constructors
    Package() = default;
    Package(std::string id, std::string desc, std::string comp,
            std::string email, PackageStatus stat);

    // Rule of five (CPP Core Guidelines)
    Package(const Package&) = default;
    Package(Package&&) noexcept = default;
    Package& operator=(const Package&) = default;
    Package& operator=(Package&&) noexcept = default;
    ~Package() = default;

    // Update status with timestamp
    void update_status(PackageStatus new_status, std::string_view note = "");

    // Check if package is in a terminal state
    [[nodiscard]] bool is_terminal_state() const noexcept;

    // Check if package was recently delivered (within check interval)
    [[nodiscard]] bool is_recently_delivered(std::chrono::minutes check_interval) const;
};

} // namespace package_flow

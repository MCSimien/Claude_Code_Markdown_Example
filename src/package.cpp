#include "package.hpp"
#include <algorithm>
#include <array>

namespace package_flow {

std::string to_string(PackageStatus status) {
    switch (status) {
        case PackageStatus::Labeled:    return "Labeled";
        case PackageStatus::InRoute:    return "InRoute";
        case PackageStatus::Delivered:  return "Delivered";
        case PackageStatus::Received:   return "Received";
        case PackageStatus::Missing:    return "Missing";
        case PackageStatus::Incorrect:  return "Incorrect";
    }
    return "Unknown";
}

std::optional<PackageStatus> status_from_string(std::string_view str) {
    // Case-insensitive comparison helper
    auto to_lower = [](std::string_view s) {
        std::string result{s};
        std::ranges::transform(result, result.begin(),
            [](unsigned char c) { return std::tolower(c); });
        return result;
    };

    const auto lower_str = to_lower(str);

    static constexpr std::array status_map{
        std::pair{"labeled", PackageStatus::Labeled},
        std::pair{"inroute", PackageStatus::InRoute},
        std::pair{"delivered", PackageStatus::Delivered},
        std::pair{"received", PackageStatus::Received},
        std::pair{"missing", PackageStatus::Missing},
        std::pair{"incorrect", PackageStatus::Incorrect}
    };

    for (const auto& [name, status] : status_map) {
        if (lower_str == name) {
            return status;
        }
    }

    return std::nullopt;
}

Package::Package(std::string id, std::string desc, std::string comp,
                 std::string email, PackageStatus stat)
    : id{std::move(id)}
    , description{std::move(desc)}
    , company{std::move(comp)}
    , customer_email{std::move(email)}
    , status{stat}
    , last_updated{std::chrono::system_clock::now()}
    , notes{}
{}

void Package::update_status(PackageStatus new_status, std::string_view note) {
    status = new_status;
    last_updated = std::chrono::system_clock::now();
    if (!note.empty()) {
        notes = note;
    }
}

bool Package::is_terminal_state() const noexcept {
    return status == PackageStatus::Received ||
           status == PackageStatus::Missing ||
           status == PackageStatus::Incorrect;
}

bool Package::is_recently_delivered(std::chrono::minutes check_interval) const {
    if (status != PackageStatus::Delivered) {
        return false;
    }

    const auto now = std::chrono::system_clock::now();
    const auto time_since_update = std::chrono::duration_cast<std::chrono::minutes>(
        now - last_updated);

    return time_since_update <= check_interval;
}

} // namespace package_flow

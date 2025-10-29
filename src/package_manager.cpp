#include "package_manager.hpp"
#include <algorithm>

namespace package_flow {

PackageManager::PackageManager(std::unique_ptr<ICsvParser> parser,
                               const std::filesystem::path& csv_path)
    : csv_parser_{std::move(parser)}
    , csv_path_{csv_path}
    , packages_{}
    , notified_ids_{}
    , last_error_{}
{}

bool PackageManager::load_packages() {
    auto result = csv_parser_->parse(csv_path_);
    if (!result) {
        last_error_ = to_string(result.error());
        return false;
    }

    packages_ = std::move(*result);
    return true;
}

bool PackageManager::save_packages() {
    auto result = csv_parser_->write(csv_path_, packages_);
    if (!result) {
        last_error_ = to_string(result.error());
        return false;
    }

    return true;
}

std::optional<Package> PackageManager::get_package(std::string_view id) const {
    auto it = std::ranges::find_if(packages_,
        [id](const Package& p) { return p.id == id; });

    if (it != packages_.end()) {
        return *it;
    }

    return std::nullopt;
}

const std::vector<Package>& PackageManager::get_all_packages() const noexcept {
    return packages_;
}

std::vector<Package> PackageManager::get_packages_by_status(PackageStatus status) const {
    std::vector<Package> filtered;

    std::ranges::copy_if(packages_, std::back_inserter(filtered),
        [status](const Package& p) { return p.status == status; });

    return filtered;
}

bool PackageManager::mark_as_received(std::string_view id) {
    auto it = find_package(id);
    if (it == packages_.end()) {
        last_error_ = "Package not found: " + std::string{id};
        return false;
    }

    if (it->status != PackageStatus::Delivered) {
        last_error_ = "Package must be in 'Delivered' status to mark as received";
        return false;
    }

    it->update_status(PackageStatus::Received, "Marked as received by customer");
    return save_packages();
}

bool PackageManager::mark_as_missing(std::string_view id, std::string_view notes) {
    auto it = find_package(id);
    if (it == packages_.end()) {
        last_error_ = "Package not found: " + std::string{id};
        return false;
    }

    if (it->status != PackageStatus::Delivered) {
        last_error_ = "Package must be in 'Delivered' status to mark as missing";
        return false;
    }

    it->update_status(PackageStatus::Missing, notes);
    return save_packages();
}

bool PackageManager::mark_as_incorrect(std::string_view id, std::string_view explanation) {
    auto it = find_package(id);
    if (it == packages_.end()) {
        last_error_ = "Package not found: " + std::string{id};
        return false;
    }

    // Can mark as incorrect if delivered or received
    if (it->status != PackageStatus::Delivered && it->status != PackageStatus::Received) {
        last_error_ = "Package must be delivered or received to mark as incorrect";
        return false;
    }

    it->update_status(PackageStatus::Incorrect, explanation);
    return save_packages();
}

std::vector<Package> PackageManager::get_newly_delivered_packages() {
    std::vector<Package> newly_delivered;

    for (const auto& package : packages_) {
        if (package.status == PackageStatus::Delivered) {
            // Check if not already notified
            if (std::ranges::find(notified_ids_, package.id) == notified_ids_.end()) {
                newly_delivered.push_back(package);
            }
        }
    }

    return newly_delivered;
}

void PackageManager::mark_as_notified(const std::vector<std::string>& package_ids) {
    for (const auto& id : package_ids) {
        if (std::ranges::find(notified_ids_, id) == notified_ids_.end()) {
            notified_ids_.push_back(id);
        }
    }
}

const std::string& PackageManager::get_last_error() const noexcept {
    return last_error_;
}

bool PackageManager::archive_received_packages(const std::filesystem::path& archive_path) {
    // Get all received packages
    auto received = get_packages_by_status(PackageStatus::Received);

    if (received.empty()) {
        last_error_ = "No received packages to archive";
        return false;
    }

    // Load existing archive if it exists
    std::vector<Package> archived_packages;
    if (std::filesystem::exists(archive_path)) {
        auto archive_parser = std::make_unique<CsvParser>();
        auto result = archive_parser->parse(archive_path);
        if (result) {
            archived_packages = std::move(*result);
        }
    }

    // Add received packages to archive
    archived_packages.insert(archived_packages.end(), received.begin(), received.end());

    // Write to archive file
    auto archive_parser = std::make_unique<CsvParser>();
    auto write_result = archive_parser->write(archive_path, archived_packages);
    if (!write_result) {
        last_error_ = "Failed to write archive file: " + to_string(write_result.error());
        return false;
    }

    // Remove received packages from active list
    packages_.erase(
        std::remove_if(packages_.begin(), packages_.end(),
            [](const Package& p) { return p.status == PackageStatus::Received; }),
        packages_.end()
    );

    // Save updated active packages
    if (!save_packages()) {
        last_error_ = "Failed to save active packages after archiving";
        return false;
    }

    return true;
}

std::vector<Package> PackageManager::get_packages_needing_followup() const {
    std::vector<Package> followup_packages;

    std::ranges::copy_if(packages_, std::back_inserter(followup_packages),
        [](const Package& p) {
            return p.status == PackageStatus::Missing ||
                   p.status == PackageStatus::Incorrect;
        });

    return followup_packages;
}

size_t PackageManager::get_followup_count() const {
    return std::ranges::count_if(packages_,
        [](const Package& p) {
            return p.status == PackageStatus::Missing ||
                   p.status == PackageStatus::Incorrect;
        });
}

std::vector<Package>::iterator PackageManager::find_package(std::string_view id) {
    return std::ranges::find_if(packages_,
        [id](const Package& p) { return p.id == id; });
}

} // namespace package_flow

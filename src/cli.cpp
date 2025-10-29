#include "cli.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace package_flow {

CLI::CLI(std::unique_ptr<PackageManager> manager,
         std::unique_ptr<IEmailGenerator> email_gen)
    : package_manager_{std::move(manager)}
    , email_generator_{std::move(email_gen)}
{}

CLI::~CLI() {
    monitoring_active_ = false;
    // jthread will automatically join on destruction
}

void CLI::show_menu() const {
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "Package Flow - Package Tracking System\n";
    std::cout << std::string(60, '=') << "\n";
    std::cout << "1. Check Package Status\n";
    std::cout << "2. Mark Packages as Received\n";
    std::cout << "3. Report Missing Packages\n";
    std::cout << "4. Report Incorrect Packages\n";
    std::cout << "5. Start/Stop Delivery Monitoring\n";
    std::cout << "6. Set Monitoring Interval\n";
    std::cout << "7. Archive Received Packages\n";
    std::cout << "8. View Follow-up Reminders\n";
    std::cout << "9. Exit\n";
    std::cout << std::string(60, '-') << "\n";
    if (monitoring_active_) {
        std::cout << "Monitoring: ACTIVE (checking every "
                  << check_interval_.count() << " minutes)\n";
    } else {
        std::cout << "Monitoring: INACTIVE\n";
    }

    // Show follow-up reminders count
    const auto followup_count = package_manager_->get_followup_count();
    if (followup_count > 0) {
        std::cout << "Follow-up Reminders: " << followup_count << " package(s) need attention\n";
    }
    std::cout << std::string(60, '=') << "\n";
}

void CLI::run() {
    std::cout << "Welcome to Package Flow!\n";
    std::cout << "Loading packages from CSV...\n";

    if (!package_manager_->load_packages()) {
        std::cerr << "Error loading packages: "
                  << package_manager_->get_last_error() << "\n";
        return;
    }

    std::cout << "Successfully loaded "
              << package_manager_->get_all_packages().size()
              << " packages.\n";

    bool running = true;
    while (running) {
        show_menu();
        std::cout << "Enter your choice: ";

        std::string choice_str;
        std::getline(std::cin, choice_str);

        try {
            const int choice = std::stoi(choice_str);

            switch (choice) {
                case 1: handle_status_command(); break;
                case 2: handle_received_command(); break;
                case 3: handle_missing_command(); break;
                case 4: handle_incorrect_command(); break;
                case 5: handle_monitoring_command(); break;
                case 6: handle_set_interval_command(); break;
                case 7: handle_archive_command(); break;
                case 8: handle_followup_reminders_command(); break;
                case 9:
                    std::cout << "Goodbye!\n";
                    running = false;
                    break;
                default:
                    std::cout << "Invalid choice. Please try again.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Invalid input. Please enter a number.\n";
        }
    }
}

void CLI::handle_status_command() {
    std::cout << "\n1. View specific package(s)\n";
    std::cout << "2. View all packages\n";
    std::cout << "Choose option: ";

    std::string choice_str;
    std::getline(std::cin, choice_str);

    try {
        const int choice = std::stoi(choice_str);

        if (choice == 1) {
            std::cout << "Enter package ID(s) (comma-separated): ";
            std::string ids_str;
            std::getline(std::cin, ids_str);

            const auto ids = parse_package_ids(ids_str);
            for (const auto& id : ids) {
                if (auto package = package_manager_->get_package(id)) {
                    show_package_status(*package);
                } else {
                    std::cout << "Package not found: " << id << "\n";
                }
            }
        } else if (choice == 2) {
            const auto& packages = package_manager_->get_all_packages();
            std::cout << "\nShowing all " << packages.size() << " packages:\n";
            for (const auto& package : packages) {
                show_package_status(package);
            }
        } else {
            std::cout << "Invalid choice.\n";
        }
    } catch (const std::exception& e) {
        std::cout << "Invalid input.\n";
    }
}

void CLI::handle_received_command() {
    std::cout << "Enter package ID(s) of received packages (comma-separated): ";
    std::string ids_str;
    std::getline(std::cin, ids_str);

    const auto ids = parse_package_ids(ids_str);
    int success_count = 0;

    for (const auto& id : ids) {
        if (package_manager_->mark_as_received(id)) {
            std::cout << "Package " << id << " marked as received.\n";
            ++success_count;
        } else {
            std::cout << "Failed to mark package " << id << " as received: "
                      << package_manager_->get_last_error() << "\n";
        }
    }

    if (success_count > 0) {
        std::cout << "Successfully marked " << success_count
                  << " package(s) as received.\n";
    }
}

void CLI::handle_missing_command() {
    std::cout << "Enter package ID(s) of missing packages (comma-separated): ";
    std::string ids_str;
    std::getline(std::cin, ids_str);

    const auto ids = parse_package_ids(ids_str);

    for (const auto& id : ids) {
        std::cout << "Enter notes about missing package " << id << ": ";
        std::string notes;
        std::getline(std::cin, notes);

        if (package_manager_->mark_as_missing(id, notes)) {
            std::cout << "Package " << id << " marked as missing.\n";

            // Generate and send email
            if (auto package = package_manager_->get_package(id)) {
                const auto email = email_generator_->generate_missing_package_email(*package);
                email_generator_->send_email(email);
            }
        } else {
            std::cout << "Failed to mark package as missing: "
                      << package_manager_->get_last_error() << "\n";
        }
    }
}

void CLI::handle_incorrect_command() {
    std::cout << "Enter package ID of incorrect package: ";
    std::string id;
    std::getline(std::cin, id);

    std::cout << "Enter explanation of what is incorrect: ";
    std::string explanation;
    std::getline(std::cin, explanation);

    if (package_manager_->mark_as_incorrect(id, explanation)) {
        std::cout << "Package " << id << " marked as incorrect.\n";

        // Generate and send email
        if (auto package = package_manager_->get_package(id)) {
            const auto email = email_generator_->generate_incorrect_package_email(
                *package, explanation);
            email_generator_->send_email(email);
        }
    } else {
        std::cout << "Failed to mark package as incorrect: "
                  << package_manager_->get_last_error() << "\n";
    }
}

void CLI::handle_monitoring_command() {
    if (monitoring_active_) {
        std::cout << "Stopping delivery monitoring...\n";
        monitoring_active_ = false;
        monitor_thread_.reset();
        std::cout << "Monitoring stopped.\n";
    } else {
        std::cout << "Starting delivery monitoring (checking every "
                  << check_interval_.count() << " minutes)...\n";
        monitoring_active_ = true;
        monitor_thread_ = std::make_unique<std::jthread>(
            [this](std::stop_token) { monitor_deliveries(); });
        std::cout << "Monitoring started.\n";
    }
}

void CLI::handle_set_interval_command() {
    std::cout << "Enter monitoring interval in minutes: ";
    std::string interval_str;
    std::getline(std::cin, interval_str);

    try {
        const int minutes = std::stoi(interval_str);
        if (minutes > 0 && minutes <= 1440) { // Max 24 hours
            check_interval_ = std::chrono::minutes{minutes};
            std::cout << "Monitoring interval set to " << minutes << " minutes.\n";

            // Restart monitoring if active
            if (monitoring_active_) {
                std::cout << "Restarting monitoring with new interval...\n";
                monitoring_active_ = false;
                monitor_thread_.reset();
                monitoring_active_ = true;
                monitor_thread_ = std::make_unique<std::jthread>(
                    [this](std::stop_token) { monitor_deliveries(); });
            }
        } else {
            std::cout << "Invalid interval. Must be between 1 and 1440 minutes.\n";
        }
    } catch (const std::exception& e) {
        std::cout << "Invalid input.\n";
    }
}

void CLI::monitor_deliveries() {
    while (monitoring_active_) {
        // Check for newly delivered packages
        static_cast<void>(package_manager_->load_packages()); // Reload to get latest status
        const auto newly_delivered = package_manager_->get_newly_delivered_packages();

        if (!newly_delivered.empty()) {
            std::cout << "\n" << std::string(60, '*') << "\n";
            std::cout << "DELIVERY NOTIFICATION!\n";
            std::cout << std::string(60, '*') << "\n";
            std::cout << newly_delivered.size()
                      << " package(s) have been delivered:\n\n";

            std::vector<std::string> notified_ids;
            for (const auto& package : newly_delivered) {
                std::cout << "Package ID: " << package.id << "\n";
                std::cout << "Description: " << package.description << "\n";
                std::cout << "Company: " << package.company << "\n";
                std::cout << std::string(60, '-') << "\n";
                notified_ids.push_back(package.id);
            }

            std::cout << "\nWARNING: Please retrieve your packages promptly!\n";
            std::cout << "Porch pirates may take unattended packages!\n";
            std::cout << std::string(60, '*') << "\n\n";

            package_manager_->mark_as_notified(notified_ids);
        }

        // Sleep for the check interval
        std::this_thread::sleep_for(check_interval_);
    }
}

void CLI::show_package_status(const Package& package) const {
    std::cout << "\n" << std::string(50, '-') << "\n";
    std::cout << "Package ID: " << package.id << "\n";
    std::cout << "Description: " << package.description << "\n";
    std::cout << "Company: " << package.company << "\n";
    std::cout << "Status: " << to_string(package.status) << "\n";

    // Format timestamp
    const auto time_t = std::chrono::system_clock::to_time_t(package.last_updated);
    std::cout << "Last Updated: "
              << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S")
              << "\n";

    if (!package.notes.empty()) {
        std::cout << "Notes: " << package.notes << "\n";
    }
    std::cout << std::string(50, '-') << "\n";
}

void CLI::handle_archive_command() {
    std::cout << "\n=== Archive Received Packages ===\n";

    // Check if there are any received packages
    const auto received = package_manager_->get_packages_by_status(PackageStatus::Received);

    if (received.empty()) {
        std::cout << "No received packages to archive.\n";
        return;
    }

    std::cout << "Found " << received.size() << " received package(s):\n";
    for (const auto& package : received) {
        std::cout << "  - " << package.id << ": " << package.description << "\n";
    }

    if (!get_user_confirmation("\nArchive these packages to archived_packages.csv?")) {
        std::cout << "Archive operation cancelled.\n";
        return;
    }

    if (package_manager_->archive_received_packages("../archived_packages.csv")) {
        std::cout << "Successfully archived " << received.size()
                  << " package(s) to archived_packages.csv\n";
        std::cout << "Packages removed from active tracking.\n";
    } else {
        std::cout << "Failed to archive packages: "
                  << package_manager_->get_last_error() << "\n";
    }
}

void CLI::handle_followup_reminders_command() {
    std::cout << "\n=== Follow-up Reminders ===\n";

    const auto followup_packages = package_manager_->get_packages_needing_followup();

    if (followup_packages.empty()) {
        std::cout << "No packages requiring follow-up. Great job!\n";
        return;
    }

    std::cout << "You have " << followup_packages.size()
              << " package(s) that need follow-up:\n\n";

    for (const auto& package : followup_packages) {
        show_followup_reminder(package);
    }

    std::cout << "\nReminder: Follow up with companies on these packages daily.\n";
}

void CLI::show_followup_reminder(const Package& package) const {
    std::cout << std::string(60, '*') << "\n";
    std::cout << "FOLLOW-UP REQUIRED\n";
    std::cout << std::string(60, '*') << "\n";
    std::cout << "Package ID: " << package.id << "\n";
    std::cout << "Description: " << package.description << "\n";
    std::cout << "Company: " << package.company << "\n";
    std::cout << "Status: " << to_string(package.status) << "\n";

    // Calculate days since issue reported
    const auto now = std::chrono::system_clock::now();
    const auto time_since = std::chrono::duration_cast<std::chrono::hours>(
        now - package.last_updated);
    const auto days = time_since.count() / 24;

    std::cout << "Days since reported: " << days << " day(s)\n";

    if (!package.notes.empty()) {
        std::cout << "Issue Details: " << package.notes << "\n";
    }

    if (days >= 7) {
        std::cout << "⚠️  WARNING: This issue is over a week old!\n";
    } else if (days >= 3) {
        std::cout << "⚠️  This issue has been pending for " << days << " days\n";
    }

    std::cout << "Action: Contact " << package.company << " for resolution\n";
    std::cout << std::string(60, '*') << "\n\n";
}

bool CLI::get_user_confirmation(std::string_view prompt) {
    std::cout << prompt << " (y/n): ";
    std::string response;
    std::getline(std::cin, response);
    return !response.empty() && (response[0] == 'y' || response[0] == 'Y');
}

std::string CLI::get_user_input(std::string_view prompt) {
    std::cout << prompt << ": ";
    std::string input;
    std::getline(std::cin, input);
    return input;
}

std::vector<std::string> CLI::parse_package_ids(std::string_view input) {
    std::vector<std::string> ids;
    std::istringstream iss{std::string{input}};
    std::string id;

    while (std::getline(iss, id, ',')) {
        // Trim whitespace
        id.erase(0, id.find_first_not_of(" \t"));
        id.erase(id.find_last_not_of(" \t") + 1);

        if (!id.empty()) {
            ids.push_back(id);
        }
    }

    return ids;
}

} // namespace package_flow

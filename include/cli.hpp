#pragma once

#include "package_manager.hpp"
#include "email_generator.hpp"
#include <memory>
#include <chrono>
#include <atomic>
#include <thread>

namespace package_flow {

// Command-Line Interface for package tracking application
class CLI {
public:
    CLI(std::unique_ptr<PackageManager> manager,
        std::unique_ptr<IEmailGenerator> email_gen);

    ~CLI();

    // Disable copy and move
    CLI(const CLI&) = delete;
    CLI& operator=(const CLI&) = delete;
    CLI(CLI&&) = delete;
    CLI& operator=(CLI&&) = delete;

    // Run the main CLI loop
    void run();

private:
    std::unique_ptr<PackageManager> package_manager_;
    std::unique_ptr<IEmailGenerator> email_generator_;
    std::chrono::minutes check_interval_{5}; // Default 5 minutes
    std::atomic<bool> monitoring_active_{false};
    std::unique_ptr<std::jthread> monitor_thread_;

    // Command handlers
    void show_menu() const;
    void handle_status_command();
    void handle_received_command();
    void handle_missing_command();
    void handle_incorrect_command();
    void handle_monitoring_command();
    void handle_set_interval_command();
    void handle_archive_command();
    void handle_followup_reminders_command();
    void show_package_status(const Package& package) const;
    void show_followup_reminder(const Package& package) const;

    // Monitoring thread function
    void monitor_deliveries();

    // Helper functions
    [[nodiscard]] static bool get_user_confirmation(std::string_view prompt);
    [[nodiscard]] static std::string get_user_input(std::string_view prompt);
    [[nodiscard]] static std::vector<std::string> parse_package_ids(std::string_view input);
};

} // namespace package_flow

#include "email_generator.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>

namespace package_flow {

std::string EmailGenerator::format_timestamp(
    const std::chrono::system_clock::time_point& time) {
    const auto time_t = std::chrono::system_clock::to_time_t(time);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

Email EmailGenerator::generate_missing_package_email(const Package& package) const {
    Email email;
    email.to = package.company;
    email.subject = "Missing Package Report - Order ID: " + package.id;

    std::ostringstream body;
    body << "Dear " << package.company << ",\n\n"
         << "We are writing to report that package ID " << package.id
         << " was marked as delivered but has not been received by the customer.\n\n"
         << "Package Details:\n"
         << "  Order ID: " << package.id << "\n"
         << "  Description: " << package.description << "\n"
         << "  Delivery Status: " << to_string(package.status) << "\n"
         << "  Last Updated: " << format_timestamp(package.last_updated) << "\n"
         << "  Customer Email: " << package.customer_email << "\n";

    if (!package.notes.empty()) {
        body << "  Additional Notes: " << package.notes << "\n";
    }

    body << "\nPlease investigate this matter and provide an update on the package status.\n\n"
         << "Thank you for your attention to this matter.\n\n"
         << "Best regards,\n"
         << "Package Tracking System";

    email.body = body.str();
    return email;
}

Email EmailGenerator::generate_incorrect_package_email(
    const Package& package, std::string_view explanation) const {
    Email email;
    email.to = package.company;
    email.subject = "Incorrect Package Report - Order ID: " + package.id;

    std::ostringstream body;
    body << "Dear " << package.company << ",\n\n"
         << "We are writing to report that package ID " << package.id
         << " was received, but there is an issue with the contents.\n\n"
         << "Package Details:\n"
         << "  Order ID: " << package.id << "\n"
         << "  Description: " << package.description << "\n"
         << "  Customer Email: " << package.customer_email << "\n"
         << "  Last Updated: " << format_timestamp(package.last_updated) << "\n\n"
         << "Issue Description:\n"
         << "  " << explanation << "\n\n"
         << "Please investigate this matter and advise on the next steps for resolution.\n\n"
         << "Thank you for your attention to this matter.\n\n"
         << "Best regards,\n"
         << "Package Tracking System";

    email.body = body.str();
    return email;
}

bool EmailGenerator::send_email(const Email& email) {
    // For now, just print to stdout
    // In production, this would integrate with an email service
    std::cout << "\n" << std::string(70, '=') << "\n";
    std::cout << "EMAIL GENERATED\n";
    std::cout << std::string(70, '=') << "\n";
    std::cout << "To: " << email.to << "\n";
    std::cout << "Subject: " << email.subject << "\n";
    std::cout << std::string(70, '-') << "\n";
    std::cout << email.body << "\n";
    std::cout << std::string(70, '=') << "\n\n";

    return true;
}

} // namespace package_flow

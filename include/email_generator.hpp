#pragma once

#include "package.hpp"
#include <string>

namespace package_flow {

// Email content structure
struct Email {
    std::string to;
    std::string subject;
    std::string body;
};

// Email Generator interface for dependency injection
class IEmailGenerator {
public:
    virtual ~IEmailGenerator() = default;

    // Generate email for missing package
    [[nodiscard]] virtual Email generate_missing_package_email(const Package& package) const = 0;

    // Generate email for incorrect package
    [[nodiscard]] virtual Email generate_incorrect_package_email(
        const Package& package, std::string_view explanation) const = 0;

    // Send email (for future implementation)
    virtual bool send_email(const Email& email) = 0;
};

// Concrete Email Generator implementation
class EmailGenerator : public IEmailGenerator {
public:
    EmailGenerator() = default;

    // Disable copy, enable move
    EmailGenerator(const EmailGenerator&) = delete;
    EmailGenerator& operator=(const EmailGenerator&) = delete;
    EmailGenerator(EmailGenerator&&) noexcept = default;
    EmailGenerator& operator=(EmailGenerator&&) noexcept = default;
    ~EmailGenerator() override = default;

    [[nodiscard]] Email generate_missing_package_email(const Package& package) const override;

    [[nodiscard]] Email generate_incorrect_package_email(
        const Package& package, std::string_view explanation) const override;

    // For now, just writes email to stdout (can be extended to actually send)
    bool send_email(const Email& email) override;

private:
    [[nodiscard]] static std::string format_timestamp(
        const std::chrono::system_clock::time_point& time);
};

} // namespace package_flow

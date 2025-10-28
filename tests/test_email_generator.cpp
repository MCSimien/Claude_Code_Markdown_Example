#include <gtest/gtest.h>
#include "email_generator.hpp"

using namespace package_flow;

class EmailGeneratorTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_package_ = Package{
            "PKG001",
            "Laptop Computer",
            "TechCorp",
            "customer@example.com",
            PackageStatus::Delivered
        };
        email_gen_ = std::make_unique<EmailGenerator>();
    }

    Package test_package_;
    std::unique_ptr<EmailGenerator> email_gen_;
};

// Test generating missing package email
TEST_F(EmailGeneratorTest, GenerateMissingPackageEmail) {
    test_package_.update_status(PackageStatus::Missing, "Not found at doorstep");

    auto email = email_gen_->generate_missing_package_email(test_package_);

    EXPECT_EQ(email.to, "TechCorp");
    EXPECT_FALSE(email.subject.empty());
    EXPECT_NE(email.subject.find("PKG001"), std::string::npos);
    EXPECT_NE(email.subject.find("Missing"), std::string::npos);

    EXPECT_FALSE(email.body.empty());
    EXPECT_NE(email.body.find("PKG001"), std::string::npos);
    EXPECT_NE(email.body.find("Laptop Computer"), std::string::npos);
    EXPECT_NE(email.body.find("customer@example.com"), std::string::npos);
    EXPECT_NE(email.body.find("Not found at doorstep"), std::string::npos);
}

// Test generating incorrect package email
TEST_F(EmailGeneratorTest, GenerateIncorrectPackageEmail) {
    const std::string explanation = "Received blue laptop instead of black";

    auto email = email_gen_->generate_incorrect_package_email(test_package_, explanation);

    EXPECT_EQ(email.to, "TechCorp");
    EXPECT_FALSE(email.subject.empty());
    EXPECT_NE(email.subject.find("PKG001"), std::string::npos);
    EXPECT_NE(email.subject.find("Incorrect"), std::string::npos);

    EXPECT_FALSE(email.body.empty());
    EXPECT_NE(email.body.find("PKG001"), std::string::npos);
    EXPECT_NE(email.body.find("Laptop Computer"), std::string::npos);
    EXPECT_NE(email.body.find(explanation), std::string::npos);
}

// Test email content structure for missing package
TEST_F(EmailGeneratorTest, MissingPackageEmailStructure) {
    auto email = email_gen_->generate_missing_package_email(test_package_);

    // Check that email contains key sections
    EXPECT_NE(email.body.find("Dear"), std::string::npos);
    EXPECT_NE(email.body.find("Package Details:"), std::string::npos);
    EXPECT_NE(email.body.find("Order ID:"), std::string::npos);
    EXPECT_NE(email.body.find("Description:"), std::string::npos);
    EXPECT_NE(email.body.find("Best regards"), std::string::npos);
}

// Test email content structure for incorrect package
TEST_F(EmailGeneratorTest, IncorrectPackageEmailStructure) {
    auto email = email_gen_->generate_incorrect_package_email(
        test_package_, "Wrong item");

    // Check that email contains key sections
    EXPECT_NE(email.body.find("Dear"), std::string::npos);
    EXPECT_NE(email.body.find("Package Details:"), std::string::npos);
    EXPECT_NE(email.body.find("Issue Description:"), std::string::npos);
    EXPECT_NE(email.body.find("Best regards"), std::string::npos);
}

// Test sending email (just verifies it doesn't crash)
TEST_F(EmailGeneratorTest, SendEmail) {
    Email test_email{
        "test@example.com",
        "Test Subject",
        "Test Body"
    };

    // This will print to stdout, which is fine for testing
    EXPECT_TRUE(email_gen_->send_email(test_email));
}

// Test email with package containing notes
TEST_F(EmailGeneratorTest, EmailWithPackageNotes) {
    test_package_.notes = "Customer reported package stolen";

    auto email = email_gen_->generate_missing_package_email(test_package_);

    EXPECT_NE(email.body.find("Customer reported package stolen"), std::string::npos);
}

// Test email with empty explanation
TEST_F(EmailGeneratorTest, IncorrectPackageEmptyExplanation) {
    auto email = email_gen_->generate_incorrect_package_email(test_package_, "");

    // Should still generate valid email
    EXPECT_FALSE(email.body.empty());
    EXPECT_FALSE(email.subject.empty());
    EXPECT_EQ(email.to, "TechCorp");
}

// Test email addresses are correctly populated
TEST_F(EmailGeneratorTest, EmailAddresses) {
    Package pkg{"PKG999", "Item", "Different Company",
                "different@example.com", PackageStatus::Missing};

    auto email = email_gen_->generate_missing_package_email(pkg);

    EXPECT_EQ(email.to, "Different Company");
    EXPECT_NE(email.body.find("different@example.com"), std::string::npos);
}

#include "cli.hpp"
#include "package_manager.hpp"
#include "csv_parser.hpp"
#include "email_generator.hpp"
#include <filesystem>
#include <iostream>

int main(int argc, char* argv[]) {
    // Default CSV path
    std::filesystem::path csv_path = "../packages.csv";

    // Allow custom CSV path from command line
    if (argc > 1) {
        csv_path = argv[1];
    }

    // Create dependencies
    auto csv_parser = std::make_unique<package_flow::CsvParser>();
    auto package_manager = std::make_unique<package_flow::PackageManager>(
        std::move(csv_parser), csv_path);

    auto email_generator = std::make_unique<package_flow::EmailGenerator>();

    // Create and run CLI
    package_flow::CLI cli{std::move(package_manager), std::move(email_generator)};

    try {
        cli.run();
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}

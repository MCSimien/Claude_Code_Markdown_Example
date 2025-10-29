# Package Flow - Package Tracking System

A modern C++20 command-line application for tracking package deliveries with automated notifications and customer interaction features.

## Features

- **Package Status Tracking**: Query current status of individual or all packages
- **Automated Delivery Notifications**: Monitor packages and alert when delivered (with configurable check intervals)
- **Customer Interaction**: Mark packages as received, missing, or incorrect
- **Email Generation**: Automatically generate emails to companies for missing or incorrect packages
- **Package Archiving**: Archive received packages to a separate CSV file for historical records
- **Follow-up Reminders**: Daily reminders for packages that are missing or incorrect, with age tracking
- **CSV-based Storage**: Simple CSV file format for package data
- **Comprehensive Testing**: Full unit test suite with Google Test

## Technical Highlights

- **C++20 Standard**: Uses modern C++ features including `std::ranges`, `std::jthread`, and custom Result type
- **CPP Core Guidelines**: Follows best practices for modern C++ development
- **Modular Design**: Dependency injection for improved testability
- **Type Safety**: Strong typing with enums and structured data
- **RAII**: Proper resource management throughout

## Project Structure

```
track_packages/
├── CMakeLists.txt          # Build configuration
├── README.md               # This file
├── packages.csv            # Sample package data
├── include/                # Header files
│   ├── package.hpp
│   ├── result.hpp          # Custom Result type (C++20 compatible)
│   ├── csv_parser.hpp
│   ├── package_manager.hpp
│   ├── email_generator.hpp
│   └── cli.hpp
├── src/                    # Implementation files
│   ├── package.cpp
│   ├── csv_parser.cpp
│   ├── package_manager.cpp
│   ├── email_generator.cpp
│   ├── cli.cpp
│   └── main.cpp
└── tests/                  # Unit tests
    ├── test_package.cpp
    ├── test_csv_parser.cpp
    ├── test_package_manager.cpp
    └── test_email_generator.cpp
```

## Requirements

- **C++ Compiler**: GCC 10+, Clang 13+, or MSVC 2019+ with C++20 support
- **CMake**: Version 3.20 or higher
- **Internet Connection**: Required for downloading Google Test (first build only)

## Building the Project

### On macOS/Linux:

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build .

# Or use make directly
make -j$(nproc)
```

### On Windows (Visual Studio):

```bash
# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build . --config Release
```

## Running the Application

### Using Default CSV File (packages.csv):

```bash
./package_flow
```

### Using Custom CSV File:

```bash
./package_flow /path/to/your/packages.csv
```

## Using the Application

Once the application starts, you'll see a menu with the following options:

### 1. Check Package Status
- View specific package(s) by ID (comma-separated)
- View all packages at once

### 2. Mark Packages as Received
- Enter package IDs that have been picked up
- Packages must be in "Delivered" status

### 3. Report Missing Packages
- Report packages marked as delivered but not received
- Automatically generates email to the shipping company
- Add notes about the missing package

### 4. Report Incorrect Packages
- Report packages that were received but incorrect
- Provide explanation of the issue
- Automatically generates email to the company

### 5. Start/Stop Delivery Monitoring
- Enable automatic monitoring for delivered packages
- Alerts when packages are delivered with porch pirate warning
- Toggle on/off as needed

### 6. Set Monitoring Interval
- Configure how often to check for new deliveries
- Default: 5 minutes
- Range: 1-1440 minutes (up to 24 hours)

### 7. Archive Received Packages
- Move received packages to an archive file (archived_packages.csv)
- Keeps your active package list clean
- Maintains historical records for posterity
- Automatically removes archived packages from active tracking

### 8. View Follow-up Reminders
- View all packages that need follow-up (Missing or Incorrect status)
- Shows how many days since the issue was reported
- Displays warnings for issues over 3 or 7 days old
- Helps ensure timely follow-up with shipping companies

### 9. Exit
- Quit the application

## CSV File Format

The application uses a CSV file with the following columns:

```csv
ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes
PKG001,Laptop Computer,TechWorld,customer@email.com,Labeled,1698765432,Order confirmed
```

### Columns:
- **ID**: Unique package identifier
- **Description**: Package contents description
- **Company**: Shipping company or vendor
- **CustomerEmail**: Customer's email address
- **Status**: Current status (Labeled, InRoute, Delivered, Received, Missing, Incorrect)
- **LastUpdated**: Unix timestamp of last status update
- **Notes**: Optional notes about the package

### Status Flow:
```
Labeled → InRoute → Delivered → Received
                             ↓
                          Missing
                             ↓
                          Incorrect
```

## Running Tests

### Run All Tests:

```bash
# From build directory
./package_flow_tests

# Or with CTest
ctest --output-on-failure
```

### Run Tests with Verbose Output:

```bash
./package_flow_tests --gtest_verbose
```

### Run Specific Test Suite:

```bash
./package_flow_tests --gtest_filter=PackageTest.*
```

### Test Coverage:

The test suite includes 44 tests across 5 test suites:
- **Package Tests**: Status conversions, state transitions, timestamps
- **CSV Parser Tests**: File parsing, quoting, escaping, error handling
- **Package Manager Tests**: CRUD operations, status updates, validation
- **Email Generator Tests**: Email content generation, formatting
- **Archive and Follow-up Tests**: Package archiving, reminder tracking, follow-up counts

## Example Usage

### Checking Package Status:

```
Enter your choice: 1
1. View specific package(s)
2. View all packages
Choose option: 1
Enter package ID(s) (comma-separated): PKG001, PKG003

--------------------------------------------------
Package ID: PKG001
Description: Laptop Computer - Dell XPS 15
Company: TechWorld
Status: Labeled
Last Updated: 2023-10-31 12:30:32
Notes: Order confirmed
--------------------------------------------------
```

### Marking Package as Received:

```
Enter your choice: 2
Enter package ID(s) of received packages (comma-separated): PKG003
Package PKG003 marked as received.
Successfully marked 1 package(s) as received.
```

### Reporting Missing Package:

```
Enter your choice: 3
Enter package ID(s) of missing packages (comma-separated): PKG008
Enter notes about missing package PKG008: Package not found at doorstep
Package PKG008 marked as missing.

======================================================================
EMAIL GENERATED
======================================================================
To: TechWorld
Subject: Missing Package Report - Order ID: PKG008
----------------------------------------------------------------------
Dear TechWorld,

We are writing to report that package ID PKG008 was marked as
delivered but has not been received by the customer.
...
```

### Archiving Received Packages:

```
Enter your choice: 7

=== Archive Received Packages ===
Found 2 received package(s):
  - PKG003: USB-C Charging Cable (2-pack)
  - PKG006: Office Chair - Ergonomic

Archive these packages to archived_packages.csv? (y/n): y
Successfully archived 2 package(s) to archived_packages.csv
Packages removed from active tracking.
```

This creates/updates `archived_packages.csv` with:
```csv
ID,Description,Company,CustomerEmail,Status,LastUpdated,Notes
PKG003,USB-C Charging Cable (2-pack),Amazon Basics,bob.jones@email.com,Received,1761671920,Marked as received by customer
PKG006,Office Chair - Ergonomic,FurnitureMart,sarah.brown@email.com,Received,1761671920,Marked as received by customer
```

### Viewing Follow-up Reminders:

```
Enter your choice: 8

=== Follow-up Reminders ===
You have 1 package(s) that need follow-up:

************************************************************
FOLLOW-UP REQUIRED
************************************************************
Package ID: PKG008
Description: Monitor 27" 4K
Company: TechWorld
Status: Missing
Days since reported: 3 day(s)
Issue Details: Did not arrive at my doorstep
⚠️  This issue has been pending for 3 days
Action: Contact TechWorld for resolution
************************************************************

Reminder: Follow up with companies on these packages daily.
```

The system automatically:
- Tracks how long packages have been in Missing/Incorrect status
- Displays warnings for issues pending 3+ days
- Shows escalated warnings for issues over 7 days old
- Reminds you to follow up daily until resolved

## Development Guidelines

### Code Style:
- Follow CPP Core Guidelines
- Use modern C++ features (C++20)
- Prefer RAII and value semantics
- Use `const` and `constexpr` where appropriate
- Avoid raw pointers; use smart pointers

### Adding New Features:
1. Add interface/class declaration in `include/`
2. Implement in corresponding `src/` file
3. Add unit tests in `tests/`
4. Update CMakeLists.txt if adding new files
5. Update README with new functionality

### Testing:
- Write tests before or alongside implementation
- Aim for 80%+ code coverage
- Use mocks for external dependencies
- Include both positive and negative test cases

## Troubleshooting

### Build Errors:

**"C++20 features not available"**
- Ensure your compiler supports C++20
- Update to GCC 10+, Clang 13+, or MSVC 2019+

**"Google Test not found"**
- Ensure you have internet connection during first build
- CMake will automatically download Google Test via FetchContent

### Runtime Errors:

**"File not found: packages.csv"**
- Ensure packages.csv exists in the current directory
- Or specify custom path: `./package_flow /path/to/file.csv`

**"Invalid CSV format"**
- Check CSV file has proper header row
- Ensure all required columns are present
- Verify status values are valid

## License

This project is provided as-is for educational and practical use.

## Contributing

Contributions welcome! Please ensure:
1. Code follows CPP Core Guidelines
2. All tests pass
3. New features include tests
4. Documentation is updated

## Contact

For issues, questions, or feedback, please refer to the project documentation.

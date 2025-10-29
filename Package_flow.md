# Project: Package Flow CLI

## Overview
Build a command-line package tracking application in C++

## Features
- **Current Status**: Give the current status of the packages in the packages.csv with an option for listed package ID's and all ID's
- **Package Delivered**: Notify the customer once a package is ready for pick up. Warn that porch pirates might take it if they don't hurry. Check every 5 minutes (Have the check time modifiable by the customer)
- **Package Received**: The customer will provide the number of which packages were picked up and the program will mark them as received.
- **Package Missing**: The customer will provide the number of which packages are missing and the program will write an e-mail to the company that the package was not delivered as notified.
- **Package Incorrect**: The customer will provide the number of which package is incorrect and an explanation of what is incorrect. The program will e-mail the company and notify it of the issue.
- **Archive Received Packages**: Remove delivered packages that were picked up by the customer and move them to a local CSV file (archived_packages.csv) for posterity. This keeps the active package list clean while maintaining historical records.
- **Follow-up Reminders**: Set daily reminders to follow up on missing or incorrect packages. The system tracks how many days have passed since the issue was reported and displays warnings for aging issues (3+ days, 7+ days old).

## Technical Requirements
- C++ 20
- Please use the CPPCoreGuidelines: https://github.com/isocpp/CppCoreGuidelines
- Modular design to facilitate testing

## Unit Testing Requirements
- Use Google Test (gtest) framework for unit testing
- Create comprehensive unit tests for all core functionality including:
  - CSV file reading and parsing
  - Package status queries (individual and all packages)
  - Package state transitions (labeled, in-route, delivered, received, missing, incorrect)
  - Email generation for missing and incorrect packages
  - Package archiving functionality (moving received packages to archive file)
  - Follow-up reminder tracking (counting and retrieving packages needing attention)
  - Input validation and error handling
- Aim for at least 80% code coverage
- Include both positive test cases (expected behavior) and negative test cases (error conditions)
- Mock external dependencies (file I/O, email sending) where appropriate
- Tests should be runnable via CMake or a simple test runner script

## Project Structure Suggestions
- Separate business logic from I/O operations to improve testability
- Use dependency injection for file and email operations
- Create a test data directory with sample CSV files for testing

## Feature Implementation Details

### Archive Received Packages
- Creates/updates an `archived_packages.csv` file with received packages
- Removes archived packages from active `packages.csv` to reduce clutter
- Preserves all package metadata (ID, description, company, status, timestamps, notes)
- Appends to existing archive file to maintain historical records
- User confirmation required before archiving
- Shows preview of packages to be archived

### Follow-up Reminders
- Automatically tracks packages with Missing or Incorrect status
- Calculates and displays days since issue was reported
- Shows visual warnings:
  - Standard reminder for all issues
  - ⚠️  Warning for issues pending 3+ days
  - ⚠️  Escalated warning for issues 7+ days old
- Displays follow-up count on main menu
- Provides actionable information (which company to contact)
- Reminds user to follow up daily until resolved

## Deliverables
- Source code following C++20 standards and CPPCoreGuidelines
- Comprehensive unit test suite (44 tests across 5 test suites)
- Build configuration (CMakeLists.txt or Makefile)
- README with build and test instructions
- Sample packages.csv file for demonstration
- Archive functionality with archived_packages.csv support
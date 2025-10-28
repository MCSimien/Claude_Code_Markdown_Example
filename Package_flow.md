# Project: Package Flow CLI

## Overview
Build a command-line package tracking application in C++

## Features
- **Current Status**: Give the current status of the packages in the packages.csv with an option for listed package ID's and all ID's
- **Package Delivered**: Notify the customer once a package is ready for pick up. Warn that porch pirates might take it if they don't hurry. Check every 5 minutes (Have the check time modifiable by the customer)
- **Package Received**: The customer will provide the number of which packages were picked up and the program will mark them as received.
- **Package Missing**: The customer will provide the number of which packages are missing and the program will write an e-mail to the company that the package was not delivered as notified.
- **Package Incorrect**: The customer will provide the number of which package is incorrect and an explanation of what is incorrect. The program will e-mail the company and notify it of the issue.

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
  - Input validation and error handling
- Aim for at least 80% code coverage
- Include both positive test cases (expected behavior) and negative test cases (error conditions)
- Mock external dependencies (file I/O, email sending) where appropriate
- Tests should be runnable via CMake or a simple test runner script

## Project Structure Suggestions
- Separate business logic from I/O operations to improve testability
- Use dependency injection for file and email operations
- Create a test data directory with sample CSV files for testing

## Deliverables
- Source code following C++20 standards and CPPCoreGuidelines
- Comprehensive unit test suite
- Build configuration (CMakeLists.txt or Makefile)
- README with build and test instructions
- Sample packages.csv file for demonstration
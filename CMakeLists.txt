cmake_minimum_required(VERSION 3.20)
project(PackageFlow VERSION 1.0.0 LANGUAGES CXX)

# Set C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Add compiler warnings
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/package.cpp
    src/csv_parser.cpp
    src/package_manager.cpp
    src/email_generator.cpp
    src/cli.cpp
)

# Main executable
add_executable(package_flow src/main.cpp ${SOURCES})

# Google Test
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

# Test executable
add_executable(package_flow_tests
    tests/test_package.cpp
    tests/test_csv_parser.cpp
    tests/test_package_manager.cpp
    tests/test_email_generator.cpp
    tests/test_archive_and_followup.cpp
    ${SOURCES}
)

target_link_libraries(package_flow_tests
    GTest::gtest_main
    GTest::gmock_main
)

include(GoogleTest)
gtest_discover_tests(package_flow_tests)

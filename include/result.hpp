#pragma once

#include <variant>
#include <utility>

namespace package_flow {

// Simple Result type for C++20 (similar to std::expected in C++23)
template<typename T, typename E>
class Result {
public:
    // Constructors for value
    Result(const T& value) : data_{value} {}
    Result(T&& value) : data_{std::move(value)} {}

    // Constructors for error
    struct Error {
        E error;
        explicit Error(const E& e) : error{e} {}
        explicit Error(E&& e) : error{std::move(e)} {}
    };

    Result(Error&& err) : data_{std::move(err.error)} {}

    // Check if result contains a value
    [[nodiscard]] bool has_value() const noexcept {
        return std::holds_alternative<T>(data_);
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }

    // Access value (undefined if has error)
    [[nodiscard]] T& value() & {
        return std::get<T>(data_);
    }

    [[nodiscard]] const T& value() const & {
        return std::get<T>(data_);
    }

    [[nodiscard]] T&& value() && {
        return std::move(std::get<T>(data_));
    }

    [[nodiscard]] T& operator*() & {
        return value();
    }

    [[nodiscard]] const T& operator*() const & {
        return value();
    }

    [[nodiscard]] T&& operator*() && {
        return std::move(value());
    }

    [[nodiscard]] T* operator->() {
        return &std::get<T>(data_);
    }

    [[nodiscard]] const T* operator->() const {
        return &std::get<T>(data_);
    }

    // Access error (undefined if has value)
    [[nodiscard]] E& error() & {
        return std::get<E>(data_);
    }

    [[nodiscard]] const E& error() const & {
        return std::get<E>(data_);
    }

    [[nodiscard]] E&& error() && {
        return std::move(std::get<E>(data_));
    }

private:
    std::variant<T, E> data_;
};

// Specialization for void success type
template<typename E>
class Result<void, E> {
public:
    // Constructor for success
    Result() : has_error_{false}, error_{} {}

    // Constructor for error
    struct Error {
        E error;
        explicit Error(const E& e) : error{e} {}
        explicit Error(E&& e) : error{std::move(e)} {}
    };

    Result(Error&& err) : has_error_{true}, error_{std::move(err.error)} {}

    // Check if result contains a value
    [[nodiscard]] bool has_value() const noexcept {
        return !has_error_;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return has_value();
    }

    // Access error
    [[nodiscard]] E& error() & {
        return error_;
    }

    [[nodiscard]] const E& error() const & {
        return error_;
    }

private:
    bool has_error_;
    E error_;
};

// Helper function to create error result
template<typename E>
[[nodiscard]] auto make_error(E&& error) {
    return typename Result<void, E>::Error{std::forward<E>(error)};
}

} // namespace package_flow

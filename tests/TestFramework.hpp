#pragma once

#include <exception>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace test {

using TestFunction = void (*)();

struct TestCase {
    std::string_view name;
    TestFunction function;
};

class Failure : public std::exception {
public:
    explicit Failure(std::string message)
        : message_(std::move(message)) {}

    [[nodiscard]] const char* what() const noexcept override {
        return message_.c_str();
    }

private:
    std::string message_;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

class Registrar {
public:
    Registrar(std::string_view name, TestFunction function) {
        registry().push_back(TestCase{name, function});
    }
};

[[noreturn]] inline void reportFailure(const char* file, int line,
                                       const std::string& message) {
    throw Failure(std::string(file) + ":" + std::to_string(line) + ": " + message);
}

template <typename T>
std::string toString(const T& value) {
    std::ostringstream stream;
    stream << value;
    return stream.str();
}

} // namespace test

#define SENSOR_TEST_CASE(name)                                      \
    static void name();                                             \
    static const ::test::Registrar registrar_##name(#name, &name);  \
    static void name()

#define CHECK(...)                                                  \
    do {                                                            \
        if (!(__VA_ARGS__)) {                                       \
            ::test::reportFailure(__FILE__, __LINE__,               \
                "CHECK echoue: " #__VA_ARGS__);                     \
        }                                                           \
    } while (false)

#define CHECK_EQ(actual, expected)                                  \
    do {                                                            \
        const auto& actualValue = (actual);                         \
        const auto& expectedValue = (expected);                     \
        if (!(actualValue == expectedValue)) {                      \
            ::test::reportFailure(__FILE__, __LINE__,               \
                std::string("CHECK_EQ echoue: " #actual             \
                    " == " #expected " (obtenu: ")                  \
                    + ::test::toString(actualValue)                 \
                    + ", attendu: " + ::test::toString(expectedValue) \
                    + ")");                                         \
        }                                                           \
    } while (false)

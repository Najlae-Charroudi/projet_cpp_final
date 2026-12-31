#include <cstddef>
#include <exception>
#include <iostream>
#include <string_view>

#include "TestFramework.hpp"

namespace {

int runCase(const test::TestCase& testCase) {
    try {
        testCase.function();
        std::cout << "[ PASS ] " << testCase.name << '\n';
        return 0;
    } catch (const test::Failure& failure) {
        std::cout << "[ FAIL ] " << testCase.name << '\n'
                  << "         " << failure.what() << '\n';
    } catch (const std::exception& exception) {
        std::cout << "[ FAIL ] " << testCase.name << '\n'
                  << "         exception inattendue: " << exception.what() << '\n';
    } catch (...) {
        std::cout << "[ FAIL ] " << testCase.name << '\n'
                  << "         exception inconnue\n";
    }

    return 1;
}

void listTests() {
    for (const auto& testCase : test::registry()) {
        std::cout << testCase.name << '\n';
    }
}

} // namespace

// Demonstrations fautives isolees (comportement indefini).
// Appelees uniquement via --demo-bad=Cx, jamais par la suite CTest par defaut.
void demoBadC1();
void demoBadC2();
void demoBadC3();
void demoBadC6();

int main(int argc, char** argv) {
    if (argc > 2) {
        std::cerr << "Usage: sensor_tests [nom_du_test|--list|--demo-bad=C1|C2|C3|C6]\n";
        return 2;
    }

    if (argc == 2) {
        const std::string_view requested = argv[1];

        if (requested == "--list") {
            listTests();
            return 0;
        }

        // Execution isolee d'une demonstration fautive (pas de CTest).
        if (requested == "--demo-bad=C1") {
            demoBadC1();
            return 0;
        }
        if (requested == "--demo-bad=C2") {
            demoBadC2();
            return 0;
        }
        if (requested == "--demo-bad=C3") {
            demoBadC3();
            return 0;
        }
        if (requested == "--demo-bad=C6") {
            demoBadC6();
            return 0;
        }

        for (const auto& testCase : test::registry()) {
            if (testCase.name == requested) {
                return runCase(testCase);
            }
        }

        std::cerr << "Test inconnu: " << requested << '\n';
        return 2;
    }

    int failures = 0;
    for (const auto& testCase : test::registry()) {
        failures += runCase(testCase);
    }

    const std::size_t total = test::registry().size();
    std::cout << "\nResume: " << total << " test(s), "
              << failures << " echec(s)\n";

    return failures == 0 ? 0 : 1;
}

#pragma once

// Minimal test harness for SnakeTests. No framework.
//
//   TEST(Grid_SetCostRejectsZero) { CHECK(!grid.SetCost({0, 0}, 0)); }
//
// Each TEST registers itself at startup; tests/TestMain.cpp runs them all.

#include <vector>

namespace snaketest {

struct TestCase {
    const char* name;
    void (*body)();
};

std::vector<TestCase>& Registry();
void ReportFailure(const char* file, int line, const char* expression);
void CountCheck();

struct Registrar {
    Registrar(const char* name, void (*body)()) { Registry().push_back({name, body}); }
};

}  // namespace snaketest

#define TEST(name)                                                   \
    static void name();                                              \
    static const ::snaketest::Registrar name##_registrar(#name, &name); \
    static void name()

#define CHECK(cond)                                                        \
    do {                                                                   \
        ::snaketest::CountCheck();                                         \
        if (!(cond)) ::snaketest::ReportFailure(__FILE__, __LINE__, #cond); \
    } while (0)

// Runs every registered TEST.
// Exit code: 0 only if at least one test ran and every check passed.

#include <cstdio>

#include "testing/TestHarness.h"

namespace snaketest {

namespace {
int g_checks = 0;
int g_failures = 0;
}  // namespace

std::vector<TestCase>& Registry() {
    static std::vector<TestCase> tests;
    return tests;
}

void CountCheck() { ++g_checks; }

void ReportFailure(const char* file, int line, const char* expression) {
    ++g_failures;
    std::printf("  FAIL %s:%d: %s\n", file, line, expression);
}

}  // namespace snaketest

int main() {
    using namespace snaketest;
    int testsRun = 0;
    int testsFailed = 0;
    for (const TestCase& test : Registry()) {
        const int failuresBefore = g_failures;
        test.body();
        ++testsRun;
        const bool ok = g_failures == failuresBefore;
        if (!ok) ++testsFailed;
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", test.name);
    }
    std::printf("\n%d tests, %d checks, %d tests failed\n", testsRun, g_checks, testsFailed);
    if (testsRun == 0 || g_checks == 0) {
        std::printf("No tests ran.\n");
        return 1;
    }
    return testsFailed == 0 ? 0 : 1;
}

#include <Arduino.h>
#include "testing.h"
#include "../../src/config/Settings.h"

int main() {
    int failedTests = 0;

    for (const TestCase &test : allTests()) {
        FakeClock::reset();
        settings.begin(nullptr);
        int failuresBefore = failureCount();
        test.run();
        bool passed = failureCount() == failuresBefore;
        if (!passed) failedTests++;
        printf("[%s] %s\n", passed ? "PASS" : "FAIL", test.name);
    }

    printf("\n%zu tests, %d failed\n", allTests().size(), failedTests);
    return failedTests == 0 ? 0 : 1;
}

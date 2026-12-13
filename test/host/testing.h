#ifndef HOST_TESTING_H
#define HOST_TESTING_H

// Tiny self-registering test harness: TEST(name) { CHECK(...); }

#include <cstdio>
#include <vector>

struct TestCase {
    const char *name;
    void (*run)();
};

inline std::vector<TestCase> &allTests() {
    static std::vector<TestCase> tests;
    return tests;
}

inline int &failureCount() {
    static int failures = 0;
    return failures;
}

struct TestRegistrar {
    TestRegistrar(const char *name, void (*run)()) { allTests().push_back({name, run}); }
};

#define TEST(name) \
    static void name(); \
    static TestRegistrar registrar_##name(#name, name); \
    static void name()

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            failureCount()++; \
            printf("    FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        } \
    } while (0)

#endif //HOST_TESTING_H

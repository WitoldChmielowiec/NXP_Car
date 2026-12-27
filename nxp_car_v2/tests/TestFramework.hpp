#pragma once

#include <cmath>
#include <cstdio>
#include <vector>

namespace test {

struct Case {
    const char* name;
    void (*fn)();
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline int& checkCount() {
    static int checks = 0;
    return checks;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) { registry().push_back({name, fn}); }
};

inline void reportFailure(const char* file, int line, const char* expr) {
    std::printf("    FAIL %s:%d: %s\n", file, line, expr);
    ++failureCount();
}

inline int runAll() {
    int failedCases = 0;
    for (const Case& c : registry()) {
        const int before = failureCount();
        c.fn();
        const bool ok = failureCount() == before;
        std::printf("[%s] %s\n", ok ? "PASS" : "FAIL", c.name);
        if (!ok) ++failedCases;
    }
    std::printf("\n%zu cases, %d checks, %d failures\n", registry().size(), checkCount(),
                failureCount());
    return failureCount() == 0 ? 0 : 1;
}

} // namespace test

#define TEST_CASE(name)                                       \
    static void name();                                       \
    static ::test::Registrar registrar_##name(#name, name);  \
    static void name()

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++::test::checkCount();                                                  \
        if (!(cond)) ::test::reportFailure(__FILE__, __LINE__, #cond);           \
    } while (0)

#define CHECK_EQ(a, b)                                                              \
    do {                                                                            \
        ++::test::checkCount();                                                     \
        if (!((a) == (b))) ::test::reportFailure(__FILE__, __LINE__, #a " == " #b); \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                              \
    do {                                                                                   \
        ++::test::checkCount();                                                            \
        if (!(std::fabs(static_cast<double>(a) - static_cast<double>(b)) <= (eps)))        \
            ::test::reportFailure(__FILE__, __LINE__, #a " ~= " #b);                       \
    } while (0)

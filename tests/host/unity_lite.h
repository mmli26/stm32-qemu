/* Minimal unit-test macros (a few lines instead of pulling in Unity/CMocka). */
#pragma once
#include <stdio.h>
#include <string.h>

static int g_failures, g_checks;

#define CHECK(cond) do {                                                        \
        g_checks++;                                                             \
        if (!(cond)) {                                                          \
            g_failures++;                                                       \
            fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        }                                                                       \
    } while (0)

#define CHECK_EQ(a, b)    CHECK((a) == (b))
#define CHECK_STR(a, b)   CHECK(strcmp((a), (b)) == 0)
#define RUN(test)         do { test(); } while (0)

#define TEST_MAIN_END() do {                                                    \
        printf("%d checks, %d failures\n", g_checks, g_failures);               \
        return g_failures ? 1 : 0;                                              \
    } while (0)

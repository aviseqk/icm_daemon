#pragma once
#include <stdio.h>

#define TEST_START(name, number) printf("\n[Test: %d] %s", number, name);
#define TEST_PASS() printf("✅ PASS\n");
#define TEST_FAIL(msg)                \
    do                                \
    {                                 \
        printf("❌ FAIL: %s\n", msg); \
        return -1;                    \
    } while (0)
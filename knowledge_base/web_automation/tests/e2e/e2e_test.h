#ifndef E2E_TEST_H
#define E2E_TEST_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <errno.h>
#include <math.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_RED     "\033[31m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_BLUE    "\033[34m"
#define COLOR_MAGENTA "\033[35m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

typedef struct {
    const char *name;
    const char *tier;
    const char *domain;
    const char *description;
    void (*fn)(void);
    bool passed;
    double duration_ms;
    char error_msg[1024];
} TestCase;

typedef struct {
    TestCase tests[256];
    size_t count;
    size_t passed_count;
    size_t failed_count;
    bool current_failed;
    char current_error[1024];
    bool verbose;
} TestRegistry;

extern TestRegistry g_test_registry;

void test_registry_init(bool verbose);
void test_register(const char *name, const char *tier, const char *domain, const char *desc, void (*fn)(void));
bool test_run_single(TestCase *tc);
void test_run_all(const char *tier_filter, const char *name_pattern);
void test_print_summary(void);
void test_export_json(const char *json_path);

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_TRUE failed: (%s) at %s:%d", #cond, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_FALSE(cond) do { \
    if ((cond)) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_FALSE failed: (%s) at %s:%d", #cond, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_EQ_INT(actual, expected) do { \
    long long _act = (long long)(actual); \
    long long _exp = (long long)(expected); \
    if (_act != _exp) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_EQ_INT failed: %lld != %lld (%s != %s) at %s:%d", \
                 _act, _exp, #actual, #expected, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_EQ_UINT(actual, expected) do { \
    unsigned long long _act = (unsigned long long)(actual); \
    unsigned long long _exp = (unsigned long long)(expected); \
    if (_act != _exp) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_EQ_UINT failed: %llu != %llu (%s != %s) at %s:%d", \
                 _act, _exp, #actual, #expected, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_EQ_STR(actual, expected) do { \
    const char *_act = (const char *)(actual); \
    const char *_exp = (const char *)(expected); \
    if (!_act || !_exp || strcmp(_act, _exp) != 0) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_EQ_STR failed: \"%s\" != \"%s\" (%s != %s) at %s:%d", \
                 _act ? _act : "(null)", _exp ? _exp : "(null)", #actual, #expected, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_STR_CONTAINS(haystack, needle) do { \
    const char *_hay = (const char *)(haystack); \
    const char *_nee = (const char *)(needle); \
    if (!_hay || !_nee || strstr(_hay, _nee) == NULL) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_STR_CONTAINS failed: \"%s\" does not contain \"%s\" at %s:%d", \
                 _hay ? _hay : "(null)", _nee ? _nee : "(null)", __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_MEM_EQ(actual, expected, len) do { \
    const void *_act = (const void *)(actual); \
    const void *_exp = (const void *)(expected); \
    size_t _l = (size_t)(len); \
    if (memcmp(_act, _exp, _l) != 0) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_MEM_EQ failed for len %zu at %s:%d", _l, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_NOT_NULL(ptr) do { \
    if ((ptr) == NULL) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_NOT_NULL failed: %s is NULL at %s:%d", #ptr, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_NULL(ptr) do { \
    if ((ptr) != NULL) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_NULL failed: %s is NOT NULL at %s:%d", #ptr, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_DOUBLE_EQ(actual, expected, eps) do { \
    double _act = (double)(actual); \
    double _exp = (double)(expected); \
    double _diff = fabs(_act - _exp); \
    if (_diff > (eps)) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_DOUBLE_EQ failed: %f != %f (diff %f > %f) at %s:%d", \
                 _act, _exp, _diff, (double)(eps), __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_DOUBLE_GE(actual, min_val) do { \
    double _act = (double)(actual); \
    double _min = (double)(min_val); \
    if (_act < _min) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_DOUBLE_GE failed: %f < %f at %s:%d", \
                 _act, _min, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define ASSERT_DOUBLE_LE(actual, max_val) do { \
    double _act = (double)(actual); \
    double _max = (double)(max_val); \
    if (_act > _max) { \
        snprintf(g_test_registry.current_error, sizeof(g_test_registry.current_error), \
                 "ASSERT_DOUBLE_LE failed: %f > %f at %s:%d", \
                 _act, _max, __FILE__, __LINE__); \
        g_test_registry.current_failed = true; \
        return; \
    } \
} while (0)

#define REGISTER_TEST(tier_name, domain_name, func, description) \
    test_register(#func, tier_name, domain_name, description, func)

void register_tier1_tests(void);
void register_tier2_tests(void);
void register_tier3_tests(void);
void register_tier4_tests(void);

#endif /* E2E_TEST_H */

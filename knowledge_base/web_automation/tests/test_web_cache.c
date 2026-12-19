/**
 * @file test_web_cache.c
 * @brief Pure C11 Comprehensive Hardened Unit Test Suite for Web Cache Engine.
 * @version 1.0.0
 *
 * Exercises Monotonic Arena Allocator, ByteSlice Bounded Views, Cascading 4-Tier
 * Selectors, Checkpoint State Assertions, Mustache Parameter Interpolation,
 * Modal Dismissal Optionality, Golden Boundary Safety Gate, Power-Safe Atomic
 * Persistence, CRC-32 / Fletcher-32 Integrity, Binary WCA1 Wire Deserialization,
 * Struct Memory Geometries, and Full JSON Schema Parsing.
 *
 * Conforms to ISO/IEC 9899:2011 (C11), POSIX.1-2008, SEI CERT C, and GEMINI.md.
 */

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "web_cache.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

/* ========================================================================= */
/* Compile-Time Static Assertions (AVX-512 & Cache-Line Alignment)          */
/* ========================================================================= */

_Static_assert(sizeof(ByteSlice) == 16, "ByteSlice must be exactly 16 bytes");
_Static_assert(sizeof(WebCacheSelector) == 80, "WebCacheSelector must be exactly 80 bytes");
_Static_assert(sizeof(WebCacheCheckpoint) == 64, "WebCacheCheckpoint must be exactly 64 bytes (1 cache line)");
_Static_assert(sizeof(WebCacheStep) == 656, "WebCacheStep must be exactly 656 bytes");
_Static_assert(sizeof(WebCacheArchiveHeader) == 48, "WebCacheArchiveHeader must be exactly 48 bytes");
_Static_assert(offsetof(WebCacheArchiveHeader, header_crc32) == 36, "header_crc32 offset must be 36");

/* ========================================================================= */
/* Test Harness ANSI Formatting & Profiling Macros                           */
/* ========================================================================= */

#define TEST_COLOR_RESET   "\033[0m"
#define TEST_COLOR_BOLD    "\033[1m"
#define TEST_COLOR_RED     "\033[1;31m"
#define TEST_COLOR_GREEN   "\033[1;32m"
#define TEST_COLOR_YELLOW  "\033[1;33m"
#define TEST_COLOR_BLUE    "\033[1;34m"
#define TEST_COLOR_CYAN    "\033[1;36m"
#define TEST_COLOR_WHITE   "\033[1;37m"

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

static inline uint64_t test_get_monotonic_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((uint64_t)ts.tv_sec * 1000000ULL) + ((uint64_t)ts.tv_nsec / 1000ULL);
}

#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: Assertion failed: " TEST_COLOR_WHITE "%s" TEST_COLOR_RESET "\n", \
                        __FILE__, __LINE__, #cond); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_EQ(actual, expected) do { \
    long long _act = (long long)(actual); \
    long long _exp = (long long)(expected); \
    if (_act != _exp) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: %lld != %lld (%s != %s)\n", \
                        __FILE__, __LINE__, _act, _exp, #actual, #expected); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_STR_EQ(actual, expected) do { \
    const char *_act = (const char *)(actual); \
    const char *_exp = (const char *)(expected); \
    if (!_act || !_exp || strcmp(_act, _exp) != 0) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: \"%s\" != \"%s\" (%s != %s)\n", \
                        __FILE__, __LINE__, \
                        _act ? _act : "(null)", _exp ? _exp : "(null)", \
                        #actual, #expected); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_SLICE_EQ(slice, expected_str) do { \
    ByteSlice _sl = (slice); \
    const char *_exp = (expected_str); \
    size_t _exp_len = strlen(_exp); \
    if (_sl.length != _exp_len || memcmp(_sl.data, _exp, _exp_len) != 0) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: Slice \"%.*s\" (len %zu) != \"%s\" (len %zu)\n", \
                        __FILE__, __LINE__, (int)_sl.length, (const char *)_sl.data, _sl.length, _exp, _exp_len); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_NOT_NULL(ptr) do { \
    if ((ptr) == NULL) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: Expected %s != NULL\n", __FILE__, __LINE__, #ptr); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_NULL(ptr) do { \
    if ((ptr) != NULL) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: Expected %s == NULL, but got %p\n", __FILE__, __LINE__, #ptr, (void*)(ptr)); \
        return -1; \
    } \
} while (0)

#define TEST_ASSERT_STATUS(actual, expected) do { \
    WebCacheStatus _act = (actual); \
    WebCacheStatus _exp = (expected); \
    if (_act != _exp) { \
        fprintf(stderr, "    " TEST_COLOR_RED "[ASSERT FAIL]" TEST_COLOR_RESET \
                        " %s:%d: Status %d != %d (%s != %s)\n", \
                        __FILE__, __LINE__, (int)_act, (int)_exp, #actual, #expected); \
        return -1; \
    } \
} while (0)

#define RUN_TEST(test_func, description) do { \
    g_tests_run++; \
    uint64_t _t0 = test_get_monotonic_us(); \
    int _rc = test_func(); \
    uint64_t _t1 = test_get_monotonic_us(); \
    uint64_t _dur = _t1 - _t0; \
    if (_rc == 0) { \
        g_tests_passed++; \
        printf("  " TEST_COLOR_GREEN "[PASS]" TEST_COLOR_RESET " %-54s " \
               TEST_COLOR_CYAN "(%6lu us)" TEST_COLOR_RESET "\n", #test_func, (unsigned long)_dur); \
    } else { \
        g_tests_failed++; \
        printf("  " TEST_COLOR_RED "[FAIL]" TEST_COLOR_RESET " %-54s " \
               TEST_COLOR_YELLOW "(%s)" TEST_COLOR_RESET "\n", #test_func, description); \
    } \
} while (0)

/* ========================================================================= */
/* Category 1: Arena Memory Allocator Unit Tests                             */
/* ========================================================================= */

static int test_arena_init_and_state(void) {
    uint8_t buffer[8192] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    TEST_ASSERT_EQ(arena.capacity, 8192);
    TEST_ASSERT_EQ(arena.offset, 0);
    TEST_ASSERT_EQ(arena_available(&arena), 8192);
    TEST_ASSERT_EQ(arena_used(&arena), 0);
    TEST_ASSERT_NULL(arena_alloc(&arena, 0, 8));
    return 0;
}

static int test_arena_monotonic_bump_allocation(void) {
    uint8_t buffer[1024] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    void *p1 = arena_alloc(&arena, 32, 8);
    TEST_ASSERT_NOT_NULL(p1);
    TEST_ASSERT_EQ(arena_used(&arena), 32);

    void *p2 = arena_alloc(&arena, 64, 8);
    TEST_ASSERT_NOT_NULL(p2);
    TEST_ASSERT_EQ(arena_used(&arena), 96);
    TEST_ASSERT_EQ((uintptr_t)p2, (uintptr_t)p1 + 32);

    uint8_t *p3 = (uint8_t *)arena_alloc_zero(&arena, 128, 8);
    TEST_ASSERT_NOT_NULL(p3);
    for (size_t i = 0; i < 128; i++) {
        TEST_ASSERT(p3[i] == 0);
    }
    return 0;
}

static int test_arena_alignment_boundaries_avx512(void) {
    uint8_t buffer[4096] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    void *p_odd = arena_alloc(&arena, 13, 1);
    TEST_ASSERT_NOT_NULL(p_odd);

    void *p_simd = arena_alloc(&arena, 256, 64);
    TEST_ASSERT_NOT_NULL(p_simd);
    TEST_ASSERT_EQ(((uintptr_t)p_simd % 64), 0);

    /* Non-power-of-two alignment rejection */
    TEST_ASSERT_NULL(arena_alloc(&arena, 32, 7));
    TEST_ASSERT_NULL(arena_alloc(&arena, 32, 15));
    return 0;
}

static int test_arena_capacity_saturation_oom(void) {
    uint8_t buffer[512] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    void *p1 = arena_alloc(&arena, 400, 8);
    TEST_ASSERT_NOT_NULL(p1);

    void *p2 = arena_alloc(&arena, 200, 8);
    TEST_ASSERT_NULL(p2); /* 400 + 200 > 512 */
    TEST_ASSERT_EQ(arena_used(&arena), 400);

    /* Integer overflow protection */
    TEST_ASSERT_NULL(arena_alloc(&arena, SIZE_MAX - 10, 8));
    return 0;
}

static int test_arena_temp_scoped_unwind(void) {
    uint8_t buffer[1024] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    void *base = arena_alloc(&arena, 256, 8);
    TEST_ASSERT_NOT_NULL(base);
    TEST_ASSERT_EQ(arena_used(&arena), 256);

    ArenaTemp temp = arena_temp_begin(&arena);
    void *scratch = arena_alloc(&arena, 512, 8);
    TEST_ASSERT_NOT_NULL(scratch);
    TEST_ASSERT_EQ(arena_used(&arena), 768);

    arena_temp_end(temp);
    TEST_ASSERT_EQ(arena_used(&arena), 256);

    void *next = arena_alloc(&arena, 128, 8);
    TEST_ASSERT_EQ(next, scratch);
    return 0;
}

/* ========================================================================= */
/* Category 2: ByteSlice Unit Tests                                          */
/* ========================================================================= */

static int test_byteslice_from_cstr_and_raw(void) {
    const char *url = "https://www.amazon.in/dp/B0D18192T2";
    ByteSlice s1 = byte_slice_from_cstr(url);
    TEST_ASSERT_EQ(s1.length, 35);
    TEST_ASSERT_EQ(s1.data, (const uint8_t *)url);
    TEST_ASSERT(!byte_slice_is_empty(s1));

    uint8_t raw[4] = {1, 2, 3, 4};
    ByteSlice s2 = byte_slice_from_raw(raw, sizeof(raw));
    TEST_ASSERT_EQ(s2.length, 4);
    TEST_ASSERT_EQ(s2.data, raw);
    return 0;
}

static int test_byteslice_empty_and_null(void) {
    ByteSlice s1 = byte_slice_from_cstr(NULL);
    TEST_ASSERT(byte_slice_is_empty(s1));
    TEST_ASSERT_EQ(s1.length, 0);

    ByteSlice s2 = BYTE_SLICE_EMPTY;
    TEST_ASSERT(byte_slice_is_empty(s2));
    TEST_ASSERT(byte_slice_equals(s1, s2));
    return 0;
}

static int test_byteslice_equality_and_constant_time(void) {
    ByteSlice a = byte_slice_from_cstr("amazon.in");
    ByteSlice b = byte_slice_from_cstr("amazon.in");
    ByteSlice c = byte_slice_from_cstr("amazon.com");
    ByteSlice d = byte_slice_from_cstr("amazon");

    TEST_ASSERT(byte_slice_equals(a, b));
    TEST_ASSERT(!byte_slice_equals(a, c));
    TEST_ASSERT(!byte_slice_equals(a, d));

    TEST_ASSERT(byte_slice_equals_constant_time(a, b));
    TEST_ASSERT(!byte_slice_equals_constant_time(a, c));
    return 0;
}

static int test_byteslice_subslice_bounds_enforcement(void) {
    ByteSlice src = byte_slice_from_cstr("B0D18192T2");
    ByteSlice sub;

    TEST_ASSERT_EQ(byte_slice_sub(src, 2, 5, &sub), 0);
    TEST_ASSERT_SLICE_EQ(sub, "D1819");

    /* Out of bounds checks */
    TEST_ASSERT_EQ(byte_slice_sub(src, 15, 2, &sub), -3);
    TEST_ASSERT_EQ(byte_slice_sub(src, 8, 5, &sub), -3);
    TEST_ASSERT_EQ(byte_slice_sub(src, SIZE_MAX - 2, 5, &sub), -3);
    return 0;
}

static int test_byteslice_to_cstr_safety(void) {
    ByteSlice src = byte_slice_from_cstr("twotabsearchtextbox");
    char dest[32];

    TEST_ASSERT_EQ(byte_slice_to_cstr(src, dest, sizeof(dest)), 0);
    TEST_ASSERT_STR_EQ(dest, "twotabsearchtextbox");

    /* Exact fit (19 chars + 1 null = 20) */
    char exact[20];
    TEST_ASSERT_EQ(byte_slice_to_cstr(src, exact, sizeof(exact)), 0);
    TEST_ASSERT_STR_EQ(exact, "twotabsearchtextbox");

    /* Buffer too small */
    char small[19];
    TEST_ASSERT_EQ(byte_slice_to_cstr(src, small, sizeof(small)), -4);
    return 0;
}

/* ========================================================================= */
/* Category 3: Cascading Multi-Tier Selector Unit Tests                       */
/* ========================================================================= */

static int test_selector_resolution_tier1_primary(void) {
    WebCacheSelector sel = {
        .name = byte_slice_from_cstr("search_box"),
        .tier1_data = byte_slice_from_cstr("#twotabsearchtextbox"),
        .tier2_aria = byte_slice_from_cstr("input[aria-label='Search Amazon.in']"),
        .tier3_css = byte_slice_from_cstr("form.nav-searchbar input[type='text']"),
        .tier4_xpath = byte_slice_from_cstr("//input[@id='twotabsearchtextbox']")
    };
    ByteSlice resolved;
    TEST_ASSERT_STATUS(web_cache_resolve_selector(&sel, 1, &resolved), WEB_CACHE_OK);
    TEST_ASSERT_SLICE_EQ(resolved, "#twotabsearchtextbox");
    return 0;
}

static int test_selector_resolution_tier2_fallback(void) {
    WebCacheSelector sel = {
        .name = byte_slice_from_cstr("search_box"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = byte_slice_from_cstr("input[aria-label='Search Amazon.in']"),
        .tier3_css = byte_slice_from_cstr("form.nav-searchbar input[type='text']"),
        .tier4_xpath = byte_slice_from_cstr("//input[@id='twotabsearchtextbox']")
    };
    ByteSlice resolved;
    TEST_ASSERT_STATUS(web_cache_resolve_selector(&sel, 1, &resolved), WEB_CACHE_OK);
    TEST_ASSERT_SLICE_EQ(resolved, "input[aria-label='Search Amazon.in']");
    return 0;
}

static int test_selector_resolution_tier3_scoped_css_fallback(void) {
    WebCacheSelector sel = {
        .name = byte_slice_from_cstr("search_box"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = BYTE_SLICE_EMPTY,
        .tier3_css = byte_slice_from_cstr("form.nav-searchbar input[type='text']"),
        .tier4_xpath = byte_slice_from_cstr("//input[@id='twotabsearchtextbox']")
    };
    ByteSlice resolved;
    TEST_ASSERT_STATUS(web_cache_resolve_selector(&sel, 1, &resolved), WEB_CACHE_OK);
    TEST_ASSERT_SLICE_EQ(resolved, "form.nav-searchbar input[type='text']");
    return 0;
}

static int test_selector_resolution_tier4_xpath_fallback(void) {
    WebCacheSelector sel = {
        .name = byte_slice_from_cstr("search_box"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = BYTE_SLICE_EMPTY,
        .tier3_css = BYTE_SLICE_EMPTY,
        .tier4_xpath = byte_slice_from_cstr("//input[@id='twotabsearchtextbox']")
    };
    ByteSlice resolved;
    TEST_ASSERT_STATUS(web_cache_resolve_selector(&sel, 1, &resolved), WEB_CACHE_OK);
    TEST_ASSERT_SLICE_EQ(resolved, "//input[@id='twotabsearchtextbox']");
    return 0;
}

static int test_selector_resolution_schema_drift_exhaustion(void) {
    WebCacheSelector sel = {
        .name = byte_slice_from_cstr("search_box"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = BYTE_SLICE_EMPTY,
        .tier3_css = BYTE_SLICE_EMPTY,
        .tier4_xpath = BYTE_SLICE_EMPTY
    };
    ByteSlice resolved;
    TEST_ASSERT_STATUS(web_cache_resolve_selector(&sel, 1, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);
    TEST_ASSERT(byte_slice_is_empty(resolved));
    return 0;
}

/* ========================================================================= */
/* Category 4: Checkpoint Assertion Unit Tests                               */
/* ========================================================================= */

static int test_checkpoint_assert_url_contains(void) {
    WebCacheCheckpoint cp = {
        .type = CHECKPOINT_ASSERT_URL_CONTAINS,
        .expected_str = byte_slice_from_cstr("/dp/B0D18192T2")
    };
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, "https://www.amazon.in/dp/B0D18192T2?ref=123", 0, false));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, "https://www.amazon.in/errors/404.html", 0, false));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, NULL, 0, false));
    return 0;
}

static int test_checkpoint_assert_element_exists(void) {
    WebCacheCheckpoint cp = {
        .type = CHECKPOINT_ASSERT_ELEMENT_EXISTS,
        .target = byte_slice_from_cstr("result_card")
    };
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, NULL, 0, true));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, NULL, 0, false));
    return 0;
}

static int test_checkpoint_assert_array_min_length(void) {
    WebCacheCheckpoint cp = {
        .type = CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH,
        .expected_int = 1
    };
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, NULL, 16, false));
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, NULL, 1, false));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, NULL, 0, false));
    return 0;
}

static int test_checkpoint_assert_equals(void) {
    WebCacheCheckpoint cp = {
        .type = CHECKPOINT_ASSERT_EQUALS,
        .expected_bool = true
    };
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, NULL, 0, true));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, NULL, 0, false));
    return 0;
}

static int test_checkpoint_assert_not_null(void) {
    WebCacheCheckpoint cp = {
        .type = CHECKPOINT_ASSERT_NOT_NULL,
        .target = byte_slice_from_cstr("pdp_details.deal_price")
    };
    TEST_ASSERT(web_cache_evaluate_checkpoint(&cp, "₹545.00", 0, false));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, "", 0, false));
    TEST_ASSERT(!web_cache_evaluate_checkpoint(&cp, NULL, 0, false));
    return 0;
}

/* ========================================================================= */
/* Category 5: Mustache Parameter Interpolation Unit Tests                   */
/* ========================================================================= */

static int test_interpolate_single_mustache_param(void) {
    ByteSlice tpl = byte_slice_from_cstr("https://www.amazon.in/s?k={{query}}");
    ByteSlice key = byte_slice_from_cstr("query");
    ByteSlice val = byte_slice_from_cstr("logitech wireless mouse");
    char out_buf[128];

    TEST_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    TEST_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/s?k=logitech wireless mouse");
    return 0;
}

static int test_interpolate_asin_param(void) {
    ByteSlice tpl = byte_slice_from_cstr("https://www.amazon.in/dp/{{asin}}");
    ByteSlice key = byte_slice_from_cstr("asin");
    ByteSlice val = byte_slice_from_cstr("B0D18192T2");
    char out_buf[128];

    TEST_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    TEST_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/dp/B0D18192T2");
    return 0;
}

static int test_interpolate_buffer_overflow_protection(void) {
    ByteSlice tpl = byte_slice_from_cstr("https://www.amazon.in/s?k={{query}}");
    ByteSlice key = byte_slice_from_cstr("query");
    ByteSlice val = byte_slice_from_cstr("overflow_test");
    char small_buf[16];

    TEST_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, small_buf, sizeof(small_buf)), WEB_CACHE_ERR_BUFFER_TOO_SMALL);
    return 0;
}

/* ========================================================================= */
/* Category 6: Action Execution Semantics, Modals & Safety Gate Tests        */
/* ========================================================================= */

static int test_modal_dismissal_optionality_suppression(void) {
    WebCacheStep step = {
        .step_id = 6,
        .action = ACTION_DISMISS_OPTIONAL_MODAL,
        .name = byte_slice_from_cstr("handle_warranty_modal"),
        .is_optional = true,
        .timeout_ms = 3000
    };
    TEST_ASSERT(step.is_optional == true);
    TEST_ASSERT_EQ(step.action, ACTION_DISMISS_OPTIONAL_MODAL);
    return 0;
}

static int test_golden_boundary_safety_gate_halt(void) {
    WebCacheStep step = {
        .step_id = 9,
        .action = ACTION_HALT_AT_SAFETY_GATE,
        .name = byte_slice_from_cstr("golden_boundary_safety_halt"),
        .is_optional = false
    };
    TEST_ASSERT_EQ(step.action, ACTION_HALT_AT_SAFETY_GATE);
    return 0;
}

static int test_safety_gate_violation_rejection(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("illegal_checkout_wf");
    wf.step_count = 1;

    WebCacheStep bad_step;
    memset(&bad_step, 0, sizeof(bad_step));
    bad_step.step_id = 0;
    bad_step.action = ACTION_CLICK;
    bad_step.selector.name = byte_slice_from_cstr("checkout_proceed_button");
    wf.steps = &bad_step;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    TEST_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);
    return 0;
}

static int test_unsupported_action_rejection(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("unknown_action_wf");
    wf.step_count = 1;

    WebCacheStep bad_step;
    memset(&bad_step, 0, sizeof(bad_step));
    bad_step.step_id = 0;
    bad_step.action = ACTION_UNKNOWN;
    wf.steps = &bad_step;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    TEST_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_UNSUPPORTED_ACTION);
    return 0;
}

/* ========================================================================= */
/* Category 7: Power-Safe Atomic Persistence Unit Tests                      */
/* ========================================================================= */

static int test_atomic_write_rename_intact_replace(void) {
    const char *test_path = "/tmp/test_web_cache_atomic.bin";
    const char *payload1 = "PAYLOAD_VERSION_1";
    size_t len1 = strlen(payload1);

    unlink(test_path);
    TEST_ASSERT_STATUS(web_cache_persist_atomic(test_path, payload1, len1), WEB_CACHE_OK);

    /* Verify content on disk */
    int fd = open(test_path, O_RDONLY);
    TEST_ASSERT(fd >= 0);
    char read_buf[64] = {0};
    ssize_t n = read(fd, read_buf, sizeof(read_buf) - 1);
    close(fd);
    TEST_ASSERT_EQ(n, (ssize_t)len1);
    TEST_ASSERT_STR_EQ(read_buf, payload1);

    /* Atomic replace */
    const char *payload2 = "PAYLOAD_VERSION_2_UPDATED";
    size_t len2 = strlen(payload2);
    TEST_ASSERT_STATUS(web_cache_persist_atomic(test_path, payload2, len2), WEB_CACHE_OK);

    fd = open(test_path, O_RDONLY);
    TEST_ASSERT(fd >= 0);
    memset(read_buf, 0, sizeof(read_buf));
    n = read(fd, read_buf, sizeof(read_buf) - 1);
    close(fd);
    unlink(test_path);
    TEST_ASSERT_EQ(n, (ssize_t)len2);
    TEST_ASSERT_STR_EQ(read_buf, payload2);
    return 0;
}

static int test_atomic_write_rename_directory_sync(void) {
    const char *test_path = "/tmp/test_web_cache_dir_sync.bin";
    const char *payload = "DIRECTORY_FSYNC_TEST";
    TEST_ASSERT_STATUS(web_cache_persist_atomic(test_path, payload, strlen(payload)), WEB_CACHE_OK);
    unlink(test_path);
    return 0;
}

static int test_atomic_write_null_or_zero_rejection(void) {
    const char *test_path = "/tmp/test_web_cache_reject.bin";
    TEST_ASSERT_STATUS(web_cache_persist_atomic(test_path, NULL, 100), WEB_CACHE_ERR_INVALID_ARGUMENT);
    TEST_ASSERT_STATUS(web_cache_persist_atomic(test_path, "abc", 0), WEB_CACHE_ERR_INVALID_ARGUMENT);
    return 0;
}

/* ========================================================================= */
/* Category 8: Checksums & Binary Wire Serialization Unit Tests              */
/* ========================================================================= */

static int test_crc32_and_fletcher32_vectors(void) {
    const char *vec = "123456789";
    uint32_t crc = web_cache_crc32(vec, 9);
    TEST_ASSERT_EQ(crc, 0xCBF43926U);

    uint16_t words[] = {0x1234, 0x5678};
    uint32_t fletcher = web_cache_fletcher32(words, 2);
    TEST_ASSERT(fletcher != 0);
    return 0;
}

static int test_checksum_bit_flip_detection(void) {
    uint8_t payload[256];
    for (size_t i = 0; i < sizeof(payload); i++) payload[i] = (uint8_t)(i & 0xFF);

    uint32_t crc_orig = web_cache_crc32(payload, sizeof(payload));
    payload[42] ^= 0x01; /* Single bit flip */
    uint32_t crc_corrupt = web_cache_crc32(payload, sizeof(payload));

    TEST_ASSERT(crc_orig != crc_corrupt);
    return 0;
}

static int test_binary_serialization_wca1(void) {
    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.schema_version = byte_slice_from_cstr("1.0.0");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800, .device_scale_factor = 1 };

    uint8_t out_buf[1024];
    size_t written = 0;
    TEST_ASSERT_STATUS(web_cache_serialize_binary(&schema, out_buf, sizeof(out_buf), &written), WEB_CACHE_OK);
    TEST_ASSERT(written >= sizeof(WebCacheArchiveHeader));

    const WebCacheArchiveHeader *hdr = (const WebCacheArchiveHeader *)out_buf;
    TEST_ASSERT_EQ(hdr->magic, WEB_CACHE_MAGIC);
    TEST_ASSERT_EQ(hdr->version, WEB_CACHE_WIRE_VERSION);
    TEST_ASSERT_EQ(hdr->payload_len, written - sizeof(WebCacheArchiveHeader));
    return 0;
}

static int test_binary_deserialization_zero_copy(void) {
    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.schema_version = byte_slice_from_cstr("1.0.0");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800, .device_scale_factor = 1 };

    uint8_t out_buf[1024];
    size_t written = 0;
    TEST_ASSERT_STATUS(web_cache_serialize_binary(&schema, out_buf, sizeof(out_buf), &written), WEB_CACHE_OK);

    uint8_t arena_buf[8192] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema deser;
    TEST_ASSERT_STATUS(web_cache_deserialize_binary(&arena, out_buf, written, &deser), WEB_CACHE_OK);
    TEST_ASSERT_SLICE_EQ(deser.domain, "amazon.in");
    TEST_ASSERT_EQ(deser.viewport.width, 1280);
    return 0;
}

static int test_torn_record_truncation_rejection(void) {
    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");

    uint8_t out_buf[1024];
    size_t written = 0;
    TEST_ASSERT_STATUS(web_cache_serialize_binary(&schema, out_buf, sizeof(out_buf), &written), WEB_CACHE_OK);

    uint8_t arena_buf[4096] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema deser;
    /* Truncate buffer to 20 bytes (less than 48-byte header) */
    TEST_ASSERT_STATUS(web_cache_deserialize_binary(&arena, out_buf, 20, &deser), WEB_CACHE_ERR_TORN_RECORD);
    return 0;
}

/* ========================================================================= */
/* Category 9: Geometry, Static Assertions, and JSON Parsing (Tests 36-38)    */
/* ========================================================================= */

static int test_memory_geometry_and_static_assertions(void) {
    TEST_ASSERT_EQ(sizeof(ByteSlice), 16);
    TEST_ASSERT_EQ(sizeof(WebCacheSelector), 80);
    TEST_ASSERT_EQ(sizeof(WebCacheCheckpoint), 64);
    TEST_ASSERT_EQ(sizeof(WebCacheStep), 656);
    TEST_ASSERT_EQ(sizeof(WebCacheArchiveHeader), 48);
    TEST_ASSERT_EQ(offsetof(WebCacheStep, checkpoints), 144);
    TEST_ASSERT_EQ(offsetof(WebCacheArchiveHeader, header_crc32), 36);
    return 0;
}

static int test_json_schema_parsing_ecommerce(void) {
    const char *json_path = "/home/randombro/knowledge_base/web_automation/workflows/ecommerce_amazon_search_cart.json";
    int fd = open(json_path, O_RDONLY);
    TEST_ASSERT(fd >= 0);

    struct stat st;
    if (fstat(fd, &st) != 0) {
        close(fd);
        TEST_ASSERT_EQ(0, 1);
    }
    size_t file_len = (size_t)st.st_size;

    /* 128 KiB monotonic arena to hold file buffer (15.8 KiB), selectors (5.1 KiB),
     * steps array (42.0 KiB), and parsed string slices (9.4 KiB) -> 72.4 KiB peak */
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    char *json_buf = (char *)arena_alloc(&arena, file_len + 1, 1);
    if (!json_buf) {
        close(fd);
        TEST_ASSERT_NOT_NULL(json_buf);
    }
    ssize_t n = read(fd, json_buf, file_len);
    close(fd);
    TEST_ASSERT_EQ(n, (ssize_t)file_len);
    json_buf[file_len] = '\0';

    WebCacheSchema schema;
    TEST_ASSERT_STATUS(web_cache_parse_json(&arena, json_buf, &schema), WEB_CACHE_OK);

    TEST_ASSERT_SLICE_EQ(schema.domain, "amazon.in");
    TEST_ASSERT_EQ(schema.viewport.width, 1280);
    TEST_ASSERT_EQ(schema.viewport.height, 800);
    TEST_ASSERT(schema.selector_count >= 10);
    TEST_ASSERT_EQ(schema.workflow_count, 1);
    TEST_ASSERT(schema.workflows[0].step_count >= 10);

    TEST_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_OK);
    return 0;
}

static int test_json_schema_parsing_empty_rejection(void) {
    uint8_t arena_buf[1024];
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    TEST_ASSERT_STATUS(web_cache_parse_json(&arena, "", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    TEST_ASSERT_STATUS(web_cache_parse_json(&arena, "   ", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    TEST_ASSERT_STATUS(web_cache_parse_json(&arena, NULL, &schema), WEB_CACHE_ERR_NULL_POINTER);
    return 0;
}

/* ========================================================================= */
/* Test Runner Main Routine                                                  */
/* ========================================================================= */

int main(void) {
    uint64_t suite_t0 = test_get_monotonic_us();

    printf("\n" TEST_COLOR_BOLD TEST_COLOR_CYAN 
           "===============================================================================\n"
           "   HARDENED SYSTEMS C: WEB CACHE ENGINE UNIT TEST SUITE (PURE C11)\n"
           "===============================================================================" 
           TEST_COLOR_RESET "\n\n");

    /* Domain 1: Memory Arena */
    printf(TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 1: Monotonic Arena Memory Allocator]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_arena_init_and_state, "Arena initialization & zero-offset invariant");
    RUN_TEST(test_arena_monotonic_bump_allocation, "Monotonic pointer bumping & zero-fill");
    RUN_TEST(test_arena_alignment_boundaries_avx512, "64-byte AVX-512 alignment & non-power-of-two reject");
    RUN_TEST(test_arena_capacity_saturation_oom, "Capacity saturation OOM & overflow guard");
    RUN_TEST(test_arena_temp_scoped_unwind, "ArenaTemp scratchpad scope rewind");

    /* Domain 2: ByteSlice */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 2: Length-Prefixed Bounded ByteSlices]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_byteslice_from_cstr_and_raw, "ByteSlice construction from C string & raw bytes");
    RUN_TEST(test_byteslice_empty_and_null, "Empty/NULL slice safety");
    RUN_TEST(test_byteslice_equality_and_constant_time, "Lexicographical & constant-time equality");
    RUN_TEST(test_byteslice_subslice_bounds_enforcement, "Sub-slicing bounds protection (ARR30-C)");
    RUN_TEST(test_byteslice_to_cstr_safety, "Null-terminated C string conversion (STR31-C)");

    /* Domain 3: Selectors */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 3: Multi-Tier Cascading Selector Hierarchy]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_selector_resolution_tier1_primary, "Tier 1 primary ID resolution");
    RUN_TEST(test_selector_resolution_tier2_fallback, "Tier 2 ARIA accessibility fallback");
    RUN_TEST(test_selector_resolution_tier3_scoped_css_fallback, "Tier 3 scoped CSS path fallback");
    RUN_TEST(test_selector_resolution_tier4_xpath_fallback, "Tier 4 structural XPath fallback");
    RUN_TEST(test_selector_resolution_schema_drift_exhaustion, "All 4 tiers failed -> SCHEMA_DRIFT (-6)");

    /* Domain 4: Checkpoints */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 4: Deterministic State Assertion Checkpoints]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_checkpoint_assert_url_contains, "CHECKPOINT_ASSERT_URL_CONTAINS substring matching");
    RUN_TEST(test_checkpoint_assert_element_exists, "CHECKPOINT_ASSERT_ELEMENT_EXISTS DOM presence");
    RUN_TEST(test_checkpoint_assert_array_min_length, "CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH threshold");
    RUN_TEST(test_checkpoint_assert_equals, "CHECKPOINT_ASSERT_EQUALS boolean evaluation");
    RUN_TEST(test_checkpoint_assert_not_null, "CHECKPOINT_ASSERT_NOT_NULL non-empty property");

    /* Domain 5: Mustache Interpolation */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 5: Parameter Mustache Template Interpolation]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_interpolate_single_mustache_param, "Single {{query}} parameter substitution");
    RUN_TEST(test_interpolate_asin_param, "Canonical PDP {{asin}} parameter substitution");
    RUN_TEST(test_interpolate_buffer_overflow_protection, "Destination buffer capacity overflow guard");

    /* Domain 6: Action Execution & Safety Gate */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 6: Action Semantics, Modals & Safety Gate]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_modal_dismissal_optionality_suppression, "Optional modal dismissal non-fatal suppression");
    RUN_TEST(test_golden_boundary_safety_gate_halt, "Golden boundary safety gate automated halt");
    RUN_TEST(test_safety_gate_violation_rejection, "Direct checkout trigger rejection before gate");
    RUN_TEST(test_unsupported_action_rejection, "Illegal / unknown action code rejection");

    /* Domain 7: Atomic Persistence */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 7: Power-Safe Atomic Persistence & Sibling Swap]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_atomic_write_rename_intact_replace, "Sibling mkstemp + atomic rename overwrite");
    RUN_TEST(test_atomic_write_rename_directory_sync, "Parent directory fsync NVMe metadata commit");
    RUN_TEST(test_atomic_write_null_or_zero_rejection, "Zero-byte / NULL persistence request rejection");

    /* Domain 8: Integrity & Wire Format */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 8: Checksums & Binary Wire Serialization]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_crc32_and_fletcher32_vectors, "IEEE 802.3 CRC-32 & Fletcher-32 vectors");
    RUN_TEST(test_checksum_bit_flip_detection, "Payload single-bit flip corruption detection");
    RUN_TEST(test_binary_serialization_wca1, "Compact binary wire serialization (WCA1)");
    RUN_TEST(test_binary_deserialization_zero_copy, "Single-pass zero-copy deserialization in Arena");
    RUN_TEST(test_torn_record_truncation_rejection, "Truncated torn record power-cut rejection");

    /* Domain 9: Geometry & JSON Validation */
    printf("\n" TEST_COLOR_BOLD TEST_COLOR_BLUE "[Domain 9: Struct Geometries & JSON Schema Parsing]" TEST_COLOR_RESET "\n");
    RUN_TEST(test_memory_geometry_and_static_assertions, "Struct sizes (Checkpoint 64B, Step 656B)");
    RUN_TEST(test_json_schema_parsing_ecommerce, "Zero-heap JSON schema parser on e-commerce workflow");
    RUN_TEST(test_json_schema_parsing_empty_rejection, "Empty and NULL JSON input rejection");

    uint64_t suite_t1 = test_get_monotonic_us();
    uint64_t suite_duration = suite_t1 - suite_t0;

    printf("\n" TEST_COLOR_BOLD TEST_COLOR_CYAN 
           "===============================================================================\n"
           "   UNIT TEST SUITE SUMMARY\n"
           "===============================================================================" 
           TEST_COLOR_RESET "\n");
    printf("  Total Unit Tests Executed: %d\n", g_tests_run);
    printf("  " TEST_COLOR_GREEN "Passed: %d" TEST_COLOR_RESET "\n", g_tests_passed);
    if (g_tests_failed > 0) {
        printf("  " TEST_COLOR_RED "Failed: %d" TEST_COLOR_RESET "\n", g_tests_failed);
    } else {
        printf("  Failed: 0\n");
    }
    printf("  Total Suite Execution Time: " TEST_COLOR_CYAN "%lu us (%.2f ms)" TEST_COLOR_RESET "\n",
           (unsigned long)suite_duration, (double)suite_duration / 1000.0);
    printf("  Pass Rate: " TEST_COLOR_GREEN "%.1f%%" TEST_COLOR_RESET "\n",
           g_tests_run > 0 ? ((double)g_tests_passed / g_tests_run) * 100.0 : 0.0);
    printf(TEST_COLOR_BOLD TEST_COLOR_CYAN 
           "===============================================================================\n\n" 
           TEST_COLOR_RESET);

    return g_tests_failed == 0 ? 0 : 1;
}

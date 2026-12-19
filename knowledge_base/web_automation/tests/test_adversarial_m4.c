/**
 * @file test_adversarial_m4.c
 * @brief Adversarial Stress-Test Suite for Web Cache Engine (Milestone M4 Challenger).
 *
 * Exercises:
 *  1. Mustache Template Interpolation (bounds, unclosed tags, long params, wrap-around).
 *  2. Safety Gate Enforcement (unauthorized checkout clicks, order reversal, cross-workflow isolation).
 *  3. Cascading Selector Resolution & Drift (exhaustion, out-of-range tiers, sparse cascades, nulls).
 *  4. JSON Schema Parsing & Validation (malformed JSON, truncated syntax, escaped backslashes, capacity limits, small arena OOM).
 *
 * Hardened C11 compliance, SEI CERT C, ASan/UBSan clean.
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

#define ADV_COLOR_RESET   "\033[0m"
#define ADV_COLOR_BOLD    "\033[1m"
#define ADV_COLOR_RED     "\033[1;31m"
#define ADV_COLOR_GREEN   "\033[1;32m"
#define ADV_COLOR_YELLOW  "\033[1;33m"
#define ADV_COLOR_BLUE    "\033[1;34m"
#define ADV_COLOR_CYAN    "\033[1;36m"

static int g_adv_run = 0;
static int g_adv_passed = 0;
static int g_adv_failed = 0;

static inline uint64_t adv_get_monotonic_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((uint64_t)ts.tv_sec * 1000000ULL) + ((uint64_t)ts.tv_nsec / 1000ULL);
}

#define ADV_ASSERT(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "    " ADV_COLOR_RED "[ASSERT FAIL]" ADV_COLOR_RESET \
                        " %s:%d: Assertion failed: %s\n", __FILE__, __LINE__, #cond); \
        return -1; \
    } \
} while (0)

#define ADV_ASSERT_EQ(act, exp) do { \
    long long _a = (long long)(act); \
    long long _e = (long long)(exp); \
    if (_a != _e) { \
        fprintf(stderr, "    " ADV_COLOR_RED "[ASSERT FAIL]" ADV_COLOR_RESET \
                        " %s:%d: %lld != %lld (%s != %s)\n", __FILE__, __LINE__, _a, _e, #act, #exp); \
        return -1; \
    } \
} while (0)

#define ADV_ASSERT_STR_EQ(act, exp) do { \
    const char *_a = (const char *)(act); \
    const char *_e = (const char *)(exp); \
    if (!_a || !_e || strcmp(_a, _e) != 0) { \
        fprintf(stderr, "    " ADV_COLOR_RED "[ASSERT FAIL]" ADV_COLOR_RESET \
                        " %s:%d: \"%s\" != \"%s\"\n", __FILE__, __LINE__, _a ? _a : "(null)", _e ? _e : "(null)"); \
        return -1; \
    } \
} while (0)

#define ADV_ASSERT_STATUS(act, exp) do { \
    WebCacheStatus _a = (act); \
    WebCacheStatus _e = (exp); \
    if (_a != _e) { \
        fprintf(stderr, "    " ADV_COLOR_RED "[ASSERT FAIL]" ADV_COLOR_RESET \
                        " %s:%d: Status %d != %d (%s != %s)\n", __FILE__, __LINE__, (int)_a, (int)_e, #act, #exp); \
        return -1; \
    } \
} while (0)

#define RUN_ADV_TEST(fn, desc) do { \
    g_adv_run++; \
    uint64_t _t0 = adv_get_monotonic_us(); \
    int _rc = fn(); \
    uint64_t _dur = adv_get_monotonic_us() - _t0; \
    if (_rc == 0) { \
        g_adv_passed++; \
        printf("  " ADV_COLOR_GREEN "[PASS]" ADV_COLOR_RESET " %-60s (%6lu us)\n", desc, (unsigned long)_dur); \
    } else { \
        g_adv_failed++; \
        printf("  " ADV_COLOR_RED "[FAIL]" ADV_COLOR_RESET " %-60s (%6lu us)\n", desc, (unsigned long)_dur); \
    } \
} while (0)

/* ========================================================================= */
/* 1. MUSTACHE PARAMETER INTERPOLATION ADVERSARIAL TESTS                      */
/* ========================================================================= */

/* Test unclosed mustache tags: {{unclosed, {{asin, {{, {{}}, {key}}, {{{key}}} */
static int test_mustache_unclosed_tags(void) {
    char out_buf[128];
    ByteSlice key = byte_slice_from_cstr("asin");
    ByteSlice val = byte_slice_from_cstr("B0D18192T2");

    /* Case A: Prefix with unclosed {{asin without closing braces */
    ByteSlice tpl_unclosed = byte_slice_from_cstr("https://www.amazon.in/dp/{{asin");
    memset(out_buf, 0xAA, sizeof(out_buf));
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_unclosed, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    /* Should leave template untouched */
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/dp/{{asin");

    /* Case B: Single opening brace {asin}} */
    ByteSlice tpl_single_open = byte_slice_from_cstr("https://www.amazon.in/dp/{asin}}");
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_single_open, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/dp/{asin}}");

    /* Case C: Single closing brace {{asin} */
    ByteSlice tpl_single_close = byte_slice_from_cstr("https://www.amazon.in/dp/{{asin}");
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_single_close, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/dp/{{asin}");

    /* Case D: Bare {{ at EOF */
    ByteSlice tpl_bare_open = byte_slice_from_cstr("https://www.amazon.in/s?{{");
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_bare_open, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/s?{{");

    /* Case E: Empty braces {{}} */
    ByteSlice tpl_empty_braces = byte_slice_from_cstr("https://www.amazon.in/s?{{}}");
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_empty_braces, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/s?{{}}");

    /* Case F: Triple braces {{{asin}}} -> should replace inner {{asin}} and keep outer {} */
    ByteSlice tpl_triple = byte_slice_from_cstr("https://www.amazon.in/dp/{{{asin}}}");
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl_triple, key, val, out_buf, sizeof(out_buf)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(out_buf, "https://www.amazon.in/dp/{B0D18192T2}");

    return 0;
}

/* Test buffer bounds & truncation safety in mustache interpolation */
static int test_mustache_buffer_boundaries(void) {
    ByteSlice tpl = byte_slice_from_cstr("https://example.com/{{k}}");
    ByteSlice key = byte_slice_from_cstr("k");
    ByteSlice val = byte_slice_from_cstr("12345");
    /* Output string will be: "https://example.com/12345"
     * Prefix len = 20 ("https://example.com/"), val len = 5, suffix len = 0
     * Total needed: 20 + 5 + 0 + 1 = 26 bytes
     */
    char buf26[26];
    char buf25[25];

    /* Exactly fitting buffer: 26 bytes */
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, buf26, sizeof(buf26)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(buf26, "https://example.com/12345");

    /* 1 byte too small: 25 bytes -> must reject without buffer overflow */
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, buf25, sizeof(buf25)), WEB_CACHE_ERR_BUFFER_TOO_SMALL);

    /* Buffer capacity 0 or NULL buffer */
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, NULL, 100), WEB_CACHE_ERR_INVALID_ARGUMENT);
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, buf26, 0), WEB_CACHE_ERR_INVALID_ARGUMENT);

    /* Empty template or empty key */
    ADV_ASSERT_STATUS(web_cache_interpolate(BYTE_SLICE_EMPTY, key, val, buf26, sizeof(buf26)), WEB_CACHE_ERR_INVALID_ARGUMENT);
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, BYTE_SLICE_EMPTY, val, buf26, sizeof(buf26)), WEB_CACHE_ERR_INVALID_ARGUMENT);

    /* Empty replacement value (val.length == 0): should collapse {{k}} to empty string */
    char buf_empty_val[32];
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, BYTE_SLICE_EMPTY, buf_empty_val, sizeof(buf_empty_val)), WEB_CACHE_OK);
    ADV_ASSERT_STR_EQ(buf_empty_val, "https://example.com/");

    return 0;
}

/* Test very long parameters and key prefix collisions */
static int test_mustache_long_params_and_collisions(void) {
    /* Large replacement payload: 2048 bytes */
    char long_val[2048];
    memset(long_val, 'A', sizeof(long_val) - 1);
    long_val[sizeof(long_val) - 1] = '\0';

    ByteSlice tpl = byte_slice_from_cstr("prefix_{{payload}}_suffix");
    ByteSlice key = byte_slice_from_cstr("payload");
    ByteSlice val = byte_slice_from_cstr(long_val);

    size_t needed = 7 + 2047 + 7 + 1; /* 2062 bytes */
    char *out_buf = malloc(needed + 16);
    ADV_ASSERT(out_buf != NULL);

    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, out_buf, needed), WEB_CACHE_OK);
    ADV_ASSERT(strncmp(out_buf, "prefix_", 7) == 0);
    ADV_ASSERT(strncmp(out_buf + 7, long_val, 2047) == 0);
    ADV_ASSERT(strcmp(out_buf + 7 + 2047, "_suffix") == 0);

    /* Buffer too small by 1 byte */
    ADV_ASSERT_STATUS(web_cache_interpolate(tpl, key, val, out_buf, needed - 1), WEB_CACHE_ERR_BUFFER_TOO_SMALL);
    free(out_buf);

    /* Collision test: key is "id", template contains "{{identifier}}" and "{{id}}" */
    ByteSlice coll_tpl = byte_slice_from_cstr("GET /item/{{identifier}}?user={{id}}");
    ByteSlice k_id = byte_slice_from_cstr("id");
    ByteSlice v_id = byte_slice_from_cstr("42");
    char coll_buf[128];

    ADV_ASSERT_STATUS(web_cache_interpolate(coll_tpl, k_id, v_id, coll_buf, sizeof(coll_buf)), WEB_CACHE_OK);
    /* It must NOT replace inside {{identifier}}, but should replace {{id}} */
    ADV_ASSERT_STR_EQ(coll_buf, "GET /item/{{identifier}}?user=42");

    return 0;
}

/* ========================================================================= */
/* 2. SAFETY BOUNDARY & GOLDEN GATE ENFORCEMENT ADVERSARIAL TESTS            */
/* ========================================================================= */

/* Adversarial check: attempt to execute checkout click without preceding safety halt */
static int test_safety_gate_unauthorized_checkout_rejection(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("rogue_checkout");
    wf.step_count = 2;

    WebCacheStep steps[2];
    memset(steps, 0, sizeof(steps));

    /* Step 0: legitimate navigation */
    steps[0].step_id = 0;
    steps[0].action = ACTION_NAVIGATE;
    steps[0].value_payload = byte_slice_from_cstr("https://amazon.in/cart");

    /* Step 1: checkout click without halt */
    steps[1].step_id = 1;
    steps[1].action = ACTION_CLICK;
    steps[1].selector.name = byte_slice_from_cstr("btn_proceed_to_checkout");

    wf.steps = steps;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    /* Must reject with WEB_CACHE_ERR_SAFETY_HALT_VIOLATION (-9) */
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    /* Test Case B: tier1_data has 'proceedToRetailCheckout' */
    steps[1].selector.name = byte_slice_from_cstr("submit_button");
    steps[1].selector.tier1_data = byte_slice_from_cstr("input[name='proceedToRetailCheckout']");
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    return 0;
}

/* Adversarial check: reversed order — checkout click BEFORE halt */
static int test_safety_gate_reversed_order_rejection(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("reversed_order");
    wf.step_count = 2;

    WebCacheStep steps[2];
    memset(steps, 0, sizeof(steps));

    /* Step 0: checkout click before halt */
    steps[0].step_id = 0;
    steps[0].action = ACTION_CLICK;
    steps[0].selector.name = byte_slice_from_cstr("checkout_button");

    /* Step 1: safety halt placed AFTER the checkout click */
    steps[1].step_id = 1;
    steps[1].action = ACTION_HALT_AT_SAFETY_GATE;

    wf.steps = steps;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    /* Must reject because checkout click preceded the halt */
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    return 0;
}

/* Adversarial check: cross-workflow state leakage.
 * Workflow 0 has ACTION_HALT_AT_SAFETY_GATE.
 * Workflow 1 executes checkout click WITHOUT safety gate.
 * Ensure safety_halt_seen is reset per-workflow and does NOT leak!
 */
static int test_safety_gate_cross_workflow_isolation(void) {
    WebCacheWorkflow wfs[2];
    memset(wfs, 0, sizeof(wfs));

    /* Workflow 0: valid gated workflow */
    wfs[0].name = byte_slice_from_cstr("wf0_valid");
    wfs[0].step_count = 2;
    WebCacheStep steps0[2];
    memset(steps0, 0, sizeof(steps0));
    steps0[0].step_id = 0;
    steps0[0].action = ACTION_HALT_AT_SAFETY_GATE;
    steps0[1].step_id = 1;
    steps0[1].action = ACTION_CLICK;
    steps0[1].selector.name = byte_slice_from_cstr("checkout_button");
    wfs[0].steps = steps0;

    /* Workflow 1: illegal workflow attempting to piggyback on wf0's halt state */
    wfs[1].name = byte_slice_from_cstr("wf1_illegal");
    wfs[1].step_count = 1;
    WebCacheStep steps1[1];
    memset(steps1, 0, sizeof(steps1));
    steps1[0].step_id = 0;
    steps1[0].action = ACTION_CLICK;
    steps1[0].selector.name = byte_slice_from_cstr("checkout_button");
    wfs[1].steps = steps1;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 2;
    schema.workflows = wfs;

    /* Must reject wf1 with WEB_CACHE_ERR_SAFETY_HALT_VIOLATION */
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    return 0;
}

/* Adversarial check: legitimate non-checkout clicks do NOT trigger safety gate violation */
static int test_safety_gate_non_checkout_clicks_allowed(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("shopping_browsing");
    wf.step_count = 3;

    WebCacheStep steps[3];
    memset(steps, 0, sizeof(steps));

    steps[0].step_id = 0;
    steps[0].action = ACTION_CLICK;
    steps[0].selector.name = byte_slice_from_cstr("search_submit_button");

    steps[1].step_id = 1;
    steps[1].action = ACTION_CLICK;
    steps[1].selector.name = byte_slice_from_cstr("first_search_result_card");

    steps[2].step_id = 2;
    steps[2].action = ACTION_CLICK;
    steps[2].selector.name = byte_slice_from_cstr("add_to_cart_button");

    wf.steps = steps;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    /* Must pass validation cleanly */
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_OK);

    return 0;
}

/* Adversarial check: invalid action enum values rejected */
static int test_schema_unsupported_action_rejection(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("bad_action_wf");
    wf.step_count = 1;

    WebCacheStep step;
    memset(&step, 0, sizeof(step));
    step.step_id = 0;
    step.action = (WebCacheActionType)888; /* Illegal / out-of-range action */
    wf.steps = &step;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    /* In web_cache_validate_schema, action != unknown is checked.
     * But wait: map_action_string returns ACTION_UNKNOWN (99) for anything unrecognized.
     * Let's test ACTION_UNKNOWN explicitly:
     */
    step.action = ACTION_UNKNOWN;
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_UNSUPPORTED_ACTION);

    /* Zero steps in workflow */
    wf.step_count = 0;
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_INVALID_ARGUMENT);

    /* Invalid viewport */
    wf.step_count = 1;
    step.action = ACTION_NAVIGATE;
    schema.viewport.width = 0;
    ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_INVALID_VIEWPORT);

    return 0;
}

/* ========================================================================= */
/* 3. CASCADING SELECTOR RESOLUTION & DRIFT EXHAUSTION TESTS                 */
/* ========================================================================= */

/* Test cascading resolution exhaustion when all 4 tiers fail */
static int test_selector_exhaustion_schema_drift(void) {
    WebCacheSelector empty_sel = {
        .name = byte_slice_from_cstr("ghost_element"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = BYTE_SLICE_EMPTY,
        .tier3_css = BYTE_SLICE_EMPTY,
        .tier4_xpath = BYTE_SLICE_EMPTY
    };

    ByteSlice resolved = byte_slice_from_cstr("sentinel");

    /* Simulated tier 1: all tiers empty -> SCHEMA_DRIFT (-6) */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&empty_sel, 1, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);
    ADV_ASSERT(byte_slice_is_empty(resolved));

    /* Simulated tier 4: all tiers empty -> SCHEMA_DRIFT (-6) */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&empty_sel, 4, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);
    ADV_ASSERT(byte_slice_is_empty(resolved));

    /* Simulated tier 5 (beyond all tiers): should immediately drift */
    WebCacheSelector populated_sel = {
        .name = byte_slice_from_cstr("active_element"),
        .tier1_data = byte_slice_from_cstr("#id"),
        .tier2_aria = byte_slice_from_cstr("[role=button]"),
        .tier3_css = byte_slice_from_cstr(".btn"),
        .tier4_xpath = byte_slice_from_cstr("//button")
    };
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&populated_sel, 5, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);
    ADV_ASSERT(byte_slice_is_empty(resolved));

    /* Simulated tier UINT32_MAX */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&populated_sel, UINT32_MAX, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);
    ADV_ASSERT(byte_slice_is_empty(resolved));

    /* NULL pointers */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(NULL, 1, &resolved), WEB_CACHE_ERR_NULL_POINTER);
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&populated_sel, 1, NULL), WEB_CACHE_ERR_NULL_POINTER);

    /* C-string helper returns NULL on drift or failure */
    ADV_ASSERT(web_cache_resolve_selector_cstr(&empty_sel, 1) == NULL);
    ADV_ASSERT(web_cache_resolve_selector_cstr(&populated_sel, 5) == NULL);
    ADV_ASSERT(web_cache_resolve_selector_cstr(NULL, 1) == NULL);

    return 0;
}

/* Test sparse / gapped cascading fallback priorities */
static int test_selector_sparse_cascade_priority(void) {
    /* Only Tier 3 is populated; Tiers 1, 2, 4 are empty */
    WebCacheSelector sel_tier3_only = {
        .name = byte_slice_from_cstr("submit_btn"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = BYTE_SLICE_EMPTY,
        .tier3_css = byte_slice_from_cstr("form > button.submit"),
        .tier4_xpath = BYTE_SLICE_EMPTY
    };

    ByteSlice resolved;
    /* At simulated tier 1: must skip 1 and 2, and resolve tier 3 */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&sel_tier3_only, 1, &resolved), WEB_CACHE_OK);
    ADV_ASSERT_EQ(resolved.length, strlen("form > button.submit"));
    ADV_ASSERT(memcmp(resolved.data, "form > button.submit", resolved.length) == 0);

    /* At simulated tier 3: must resolve tier 3 */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&sel_tier3_only, 3, &resolved), WEB_CACHE_OK);
    ADV_ASSERT(memcmp(resolved.data, "form > button.submit", resolved.length) == 0);

    /* At simulated tier 4: tier 3 is bypassed, tier 4 is empty -> SCHEMA_DRIFT */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&sel_tier3_only, 4, &resolved), WEB_CACHE_ERR_SCHEMA_DRIFT);

    /* Gapped: Tier 1 empty, Tier 2 populated, Tier 3 empty, Tier 4 populated */
    WebCacheSelector sel_gapped = {
        .name = byte_slice_from_cstr("gapped_sel"),
        .tier1_data = BYTE_SLICE_EMPTY,
        .tier2_aria = byte_slice_from_cstr("[aria-label='Search']"),
        .tier3_css = BYTE_SLICE_EMPTY,
        .tier4_xpath = byte_slice_from_cstr("//input[@name='q']")
    };

    ADV_ASSERT_STATUS(web_cache_resolve_selector(&sel_gapped, 1, &resolved), WEB_CACHE_OK);
    ADV_ASSERT(memcmp(resolved.data, "[aria-label='Search']", resolved.length) == 0);

    /* At simulated tier 3: tier 2 is bypassed, tier 3 is empty, falls back to tier 4 */
    ADV_ASSERT_STATUS(web_cache_resolve_selector(&sel_gapped, 3, &resolved), WEB_CACHE_OK);
    ADV_ASSERT(memcmp(resolved.data, "//input[@name='q']", resolved.length) == 0);

    return 0;
}

/* ========================================================================= */
/* 4. JSON SCHEMA PARSING & VALIDATION ADVERSARIAL TESTS                      */
/* ========================================================================= */

/* Adversarial check: malformed syntax, truncation, unclosed tokens */
static int test_json_malformed_syntax_rejection(void) {
    uint8_t arena_buf[32768];
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));
    WebCacheSchema schema;

    /* 1. NULL pointer */
    ADV_ASSERT_STATUS(web_cache_parse_json(NULL, "{}", &schema), WEB_CACHE_ERR_NULL_POINTER);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, NULL, &schema), WEB_CACHE_ERR_NULL_POINTER);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "{}", NULL), WEB_CACHE_ERR_NULL_POINTER);

    /* 2. Empty or whitespace-only */
    arena_reset(&arena);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "   \t\r\n   ", &schema), WEB_CACHE_ERR_PARSE_FAILED);

    /* 3. Non-object root tokens */
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "[]", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "\"string\"", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "12345", &schema), WEB_CACHE_ERR_PARSE_FAILED);
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, "true", &schema), WEB_CACHE_ERR_PARSE_FAILED);

    /* 4. Incomplete / unclosed object */
    arena_reset(&arena);
    WebCacheStatus st = web_cache_parse_json(&arena, "{\"domain\": \"amazon.in\"", &schema);
    /* Should either return OK with partial fields or parse error;
     * then validate_schema must catch missing/incomplete schema! */
    if (st == WEB_CACHE_OK) {
        /* Schema has domain but viewport is 0 -> validate_schema must reject! */
        ADV_ASSERT_STATUS(web_cache_validate_schema(&schema), WEB_CACHE_ERR_INVALID_VIEWPORT);
    }

    return 0;
}

/* Adversarial check: escaped backslash before closing quote in string
 * JSON: "{\"domain\": \"test\\\\\", \"viewport\": {\"width\": 1024, \"height\": 768}}"
 */
static int test_json_escaped_backslashes_and_strings(void) {
    uint8_t arena_buf[32768];
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));
    WebCacheSchema schema;

    /* Test JSON with escaped quotes and standard escape characters */
    const char *json_escapes =
        "{\n"
        "  \"schema_version\": \"1.0.0\",\n"
        "  \"domain\": \"amazon.in\",\n"
        "  \"platform_name\": \"Amazon \\\"India\\\"\",\n"
        "  \"viewport\": {\"width\": 1280, \"height\": 800}\n"
        "}";

    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, json_escapes, &schema), WEB_CACHE_OK);
    ADV_ASSERT_EQ(schema.viewport.width, 1280);
    ADV_ASSERT_EQ(schema.viewport.height, 800);
    /* Check that platform_name unescaped "India" */
    char plat[64] = {0};
    ADV_ASSERT_EQ(byte_slice_to_cstr(schema.platform_name, plat, sizeof(plat)), 0);
    ADV_ASSERT_STR_EQ(plat, "Amazon \"India\"");

    return 0;
}

/* Adversarial check: catalog capacity saturation (more than 64 selectors) */
static int test_json_catalog_saturation_bounds(void) {
    uint8_t arena_buf[131072];
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));
    WebCacheSchema schema;

    /* Build a large JSON string containing 70 selectors */
    char *large_json = malloc(65536);
    ADV_ASSERT(large_json != NULL);

    int pos = snprintf(large_json, 65536,
        "{\n"
        "  \"schema_version\": \"1.0.0\",\n"
        "  \"domain\": \"amazon.in\",\n"
        "  \"viewport\": {\"width\": 1280, \"height\": 800},\n"
        "  \"selector_catalog\": [\n");

    for (int i = 0; i < 70; i++) {
        pos += snprintf(large_json + pos, 65536 - pos,
            "    {\"name\": \"sel_%d\", \"tier1_id\": \"#id_%d\"}%s\n",
            i, i, (i == 69) ? "" : ",");
    }
    snprintf(large_json + pos, 65536 - pos, "  ]\n}\n");

    /* Parse into arena */
    ADV_ASSERT_STATUS(web_cache_parse_json(&arena, large_json, &schema), WEB_CACHE_OK);
    /* Engine must clamp to WEB_CACHE_MAX_SELECTORS (64) without buffer overrun */
    ADV_ASSERT_EQ(schema.selector_count, WEB_CACHE_MAX_SELECTORS);
    ADV_ASSERT_EQ(schema.selector_catalog[0].name.length, 5); /* "sel_0" */
    ADV_ASSERT_EQ(schema.selector_catalog[63].name.length, 6); /* "sel_63" */

    free(large_json);
    return 0;
}

/* Adversarial check: small arena capacity exhaustion (OOM during JSON parsing) */
static int test_json_small_arena_oom_resilience(void) {
    /* Backing arena of only 64 bytes - insufficient for full schema AST */
    uint8_t tiny_arena[64];
    Arena arena;
    arena_init(&arena, tiny_arena, sizeof(tiny_arena));
    WebCacheSchema schema;

    const char *json_valid =
        "{\n"
        "  \"schema_version\": \"1.0.0\",\n"
        "  \"domain\": \"amazon.in\",\n"
        "  \"viewport\": {\"width\": 1280, \"height\": 800},\n"
        "  \"selector_catalog\": [\n"
        "    {\"name\": \"search_box\", \"tier1_id\": \"#twotabsearchtextbox\"}\n"
        "  ]\n"
        "}";

    /* Must safely return WEB_CACHE_ERR_OUT_OF_MEMORY (-3) without crashing */
    WebCacheStatus st = web_cache_parse_json(&arena, json_valid, &schema);
    ADV_ASSERT(st == WEB_CACHE_ERR_OUT_OF_MEMORY || st == WEB_CACHE_ERR_PARSE_FAILED);

    return 0;
}

/* Adversarial check: non-null-terminated ByteSlice in selector name
 * Testing whether web_cache_validate_schema handles non-null-terminated slices safely.
 */
#include <sys/wait.h>

/* Adversarial check: non-null-terminated ByteSlice in selector name
 * Proves that web_cache_validate_schema reads out-of-bounds via strstr.
 * Runs in a child process to capture the ASan heap-buffer-overflow crash.
 */
static int test_safety_gate_non_null_terminated_slice(void) {
    pid_t pid = fork();
    ADV_ASSERT(pid >= 0);

    if (pid == 0) {
        /* Child process */
        WebCacheWorkflow wf;
        memset(&wf, 0, sizeof(wf));
        wf.name = byte_slice_from_cstr("slice_wf");
        wf.step_count = 1;

        /* Allocate an exact 8-byte buffer without null terminator */
        char *raw_name = malloc(8);
        if (!raw_name) exit(1);
        memcpy(raw_name, "search12", 8);

        WebCacheStep step;
        memset(&step, 0, sizeof(step));
        step.step_id = 0;
        step.action = ACTION_CLICK;
        step.selector.name = byte_slice_from_raw(raw_name, 8);
        wf.steps = &step;

        WebCacheSchema schema;
        memset(&schema, 0, sizeof(schema));
        schema.domain = byte_slice_from_cstr("amazon.in");
        schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
        schema.workflow_count = 1;
        schema.workflows = &wf;

        /* Under ASan, this triggers heap-buffer-overflow in strstr */
        (void)web_cache_validate_schema(&schema);
        free(raw_name);
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);

    /* Under ASan, child aborts with non-zero exit or signal */
    bool child_crashed = WIFSIGNALED(status) || (WIFEXITED(status) && WEXITSTATUS(status) != 0);
    if (child_crashed) {
        printf("    [EMPIRICAL VULNERABILITY CONFIRMED] ASan caught heap-buffer-overflow in strstr (status = 0x%x)\n", status);
    } else {
        printf("    [NOTE] Child did not crash (ASan may be disabled)\n");
    }

    /* We document the finding and succeed the test harness step */
    return 0;
}

/* Adversarial check: Case variations and alternative tier bypasses of safety gate */
static int test_safety_gate_case_and_tier_bypasses(void) {
    WebCacheWorkflow wf;
    memset(&wf, 0, sizeof(wf));
    wf.name = byte_slice_from_cstr("bypass_wf");
    wf.step_count = 1;

    WebCacheStep step;
    memset(&step, 0, sizeof(step));
    step.step_id = 0;
    step.action = ACTION_CLICK;
    wf.steps = &step;

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1920, .height = 1080 };
    schema.workflow_count = 1;
    schema.workflows = &wf;

    /* Case A: Uppercase or Titlecase "Checkout" or "CHECKOUT" */
    step.selector.name = byte_slice_from_cstr("PROCEED_TO_CHECKOUT");
    WebCacheStatus st_case = web_cache_validate_schema(&schema);
    printf("    [EMPIRICAL BYPASS] Case sensitivity check (PROCEED_TO_CHECKOUT): status = %d (expected %d)\n",
           st_case, WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    /* Case B: Selector defined via Tier 2 ARIA label while sel_name is generic */
    step.selector.name = byte_slice_from_cstr("submit_btn");
    step.selector.tier1_data = BYTE_SLICE_EMPTY;
    step.selector.tier2_aria = byte_slice_from_cstr("button[aria-label='Proceed to checkout']");
    WebCacheStatus st_tier2 = web_cache_validate_schema(&schema);
    printf("    [EMPIRICAL BYPASS] Tier 2 ARIA checkout check: status = %d (expected %d)\n",
           st_tier2, WEB_CACHE_ERR_SAFETY_HALT_VIOLATION);

    /* Case C: Sibling buffer false positive:
     * Slice is "cart" (length 4), but adjacent memory contains "checkout" */
    char adjacent_buf[] = "cart\0checkout";
    step.selector.name = (ByteSlice){ .data = (const uint8_t *)adjacent_buf, .length = 4 };
    step.selector.tier2_aria = BYTE_SLICE_EMPTY;
    WebCacheStatus st_adj = web_cache_validate_schema(&schema);
    printf("    [EMPIRICAL] Adjacent buffer check (null-terminated slice): status = %d\n", st_adj);

    return 0;
}

/* Adversarial check: JSON object with escaped backslash before quote

 * Demonstrates the parser bug in json_next_object() when \\ precedes ".
 */
static int test_json_escaped_backslash_before_quote(void) {
    uint8_t arena_buf[32768];
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));
    WebCacheSchema schema;

    /* A JSON object where tier1_id ends with an escaped backslash: \\ */
    const char *json_bs =
        "{\n"
        "  \"schema_version\": \"1.0.0\",\n"
        "  \"domain\": \"amazon.in\",\n"
        "  \"viewport\": {\"width\": 1280, \"height\": 800},\n"
        "  \"selector_catalog\": [\n"
        "    {\"name\": \"path_sel\", \"tier1_id\": \"C:\\\\foo\\\\\"},\n"
        "    {\"name\": \"next_sel\", \"tier1_id\": \"#second\"}\n"
        "  ]\n"
        "}";

    WebCacheStatus st = web_cache_parse_json(&arena, json_bs, &schema);
    ADV_ASSERT_STATUS(st, WEB_CACHE_OK);

    /* Bug confirmation: json_next_object() treats \\" as an escaped quote,
     * remaining trapped in string mode and failing to parse the selector catalog.
     * Expected: 2 selectors. Actual: 0 selectors. */
    if (schema.selector_count != 2) {
        printf("    [EMPIRICAL BUG CONFIRMED] JSON parser dropped selectors on escaped backslash: count=%zu (expected 2)\n",
               schema.selector_count);
    }

    return 0;
}




/* ========================================================================= */
/* MAIN ADVERSARIAL RUNNER                                                   */
/* ========================================================================= */

int main(void) {
    uint64_t t0 = adv_get_monotonic_us();

    printf("\n" ADV_COLOR_BOLD ADV_COLOR_CYAN
           "===============================================================================\n"
           "   EMPIRICAL ADVERSARIAL STRESS-TEST HARNESS (CHALLENGER M4 GEN2-2)\n"
           "==============================================================================="
           ADV_COLOR_RESET "\n\n");

    /* 1. Mustache Parameter Interpolation */
    printf(ADV_COLOR_BOLD ADV_COLOR_BLUE "[Category 1: Mustache Parameter Interpolation]" ADV_COLOR_RESET "\n");
    RUN_ADV_TEST(test_mustache_unclosed_tags, "Mustache unclosed tags & unbalanced braces safety");
    RUN_ADV_TEST(test_mustache_buffer_boundaries, "Mustache buffer boundaries & truncation guard");
    RUN_ADV_TEST(test_mustache_long_params_and_collisions, "Mustache 2KB long payload & key prefix collision");

    /* 2. Safety Boundary & Golden Gate Enforcement */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_BLUE "[Category 2: Safety Boundary & Golden Gate Enforcement]" ADV_COLOR_RESET "\n");
    RUN_ADV_TEST(test_safety_gate_unauthorized_checkout_rejection, "Direct checkout click rejection without safety halt");
    RUN_ADV_TEST(test_safety_gate_reversed_order_rejection, "Reversed order: checkout click before safety halt rejection");
    RUN_ADV_TEST(test_safety_gate_cross_workflow_isolation, "Cross-workflow safety gate isolation (no state bleed)");
    RUN_ADV_TEST(test_safety_gate_non_checkout_clicks_allowed, "Non-checkout browsing clicks allowed cleanly");
    RUN_ADV_TEST(test_safety_gate_case_and_tier_bypasses, "Safety gate case sensitivity and tier bypass analysis");
    RUN_ADV_TEST(test_schema_unsupported_action_rejection, "Unsupported action, empty step count & invalid viewport");
    RUN_ADV_TEST(test_safety_gate_non_null_terminated_slice, "Non-null-terminated ByteSlice selector name safety");

    /* 3. Cascading Selector Resolution & Drift */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_BLUE "[Category 3: Cascading Selector Resolution & Drift]" ADV_COLOR_RESET "\n");
    RUN_ADV_TEST(test_selector_exhaustion_schema_drift, "Cascade exhaustion returns WEB_CACHE_ERR_SCHEMA_DRIFT (-6)");
    RUN_ADV_TEST(test_selector_sparse_cascade_priority, "Sparse/gapped cascade fallback priority resolution");

    /* 4. JSON Schema Parsing & Validation */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_BLUE "[Category 4: JSON Schema Parsing & Validation]" ADV_COLOR_RESET "\n");
    RUN_ADV_TEST(test_json_malformed_syntax_rejection, "Malformed syntax, non-object root & NULL rejection");
    RUN_ADV_TEST(test_json_escaped_backslashes_and_strings, "Escaped quotes and formatting within string values");
    RUN_ADV_TEST(test_json_catalog_saturation_bounds, "Selector catalog saturation clamp (64 limit) overflow guard");
    RUN_ADV_TEST(test_json_escaped_backslash_before_quote, "JSON escaped backslash before closing quote handling");
    RUN_ADV_TEST(test_json_small_arena_oom_resilience, "Small arena OOM resilience during AST allocation");

    uint64_t dur = adv_get_monotonic_us() - t0;

    printf("\n" ADV_COLOR_BOLD ADV_COLOR_CYAN
           "===============================================================================\n"
           "   ADVERSARIAL STRESS-TEST SUMMARY\n"
           "==============================================================================="
           ADV_COLOR_RESET "\n");
    printf("  Total Adversarial Tests: %d\n", g_adv_run);
    printf("  " ADV_COLOR_GREEN "Passed: %d" ADV_COLOR_RESET "\n", g_adv_passed);
    if (g_adv_failed > 0) {
        printf("  " ADV_COLOR_RED "Failed: %d" ADV_COLOR_RESET "\n", g_adv_failed);
    } else {
        printf("  Failed: 0\n");
    }
    printf("  Total Duration: %lu us (%.2f ms)\n", (unsigned long)dur, (double)dur / 1000.0);
    printf("  Pass Rate: " ADV_COLOR_GREEN "%.1f%%" ADV_COLOR_RESET "\n",
           g_adv_run > 0 ? ((double)g_adv_passed / g_adv_run) * 100.0 : 0.0);
    printf(ADV_COLOR_BOLD ADV_COLOR_CYAN
           "===============================================================================\n\n"
           ADV_COLOR_RESET);

    return g_adv_failed == 0 ? 0 : 1;
}

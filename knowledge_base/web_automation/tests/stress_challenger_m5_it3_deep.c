/**
 * @file stress_challenger_m5_it3_deep.c
 * @brief Deep Adversarial Stress Harness for Milestone M5 Iteration 3
 *
 * Subjecting web_cache.c to:
 * 1. Multi-pattern dirty memory buffers (0x00, 0x5A, 0xFF, 0xAA, 0x55, 0x01, 0x7F, 0x80, PRNG noise)
 * 2. Exhaustive selector tier omission permutations (16 combinations) & fallback cascade resolution
 * 3. Omitted workflow and step fields with dirty memory
 * 4. Binary serialization/deserialization into dirty arena memory
 * 5. Fuzzed schema JSON with dirty arena and truncated boundaries
 * 6. Checkout safety gate keyword variations and edge lengths
 * 7. Arena reuse / recycling simulating long-running daemon workloads
 */

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "web_cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <assert.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define STRESS_ASSERT(cond, msg) do { \
    g_tests_run++; \
    if (cond) { \
        g_tests_passed++; \
    } else { \
        g_tests_failed++; \
        printf("  [FAIL] %s:%d: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

#define STRESS_SECTION(name) printf("\n=== [DEEP STRESS] %s ===\n", name)

/* ------------------------------------------------------------------------- */
/* 1. Multi-Pattern Dirty Arena Testing                                      */
/* ------------------------------------------------------------------------- */
static const uint8_t DIRTY_PATTERNS[] = {
    0x00, 0x5A, 0xFF, 0xAA, 0x55, 0x01, 0x7F, 0x80, 0xDE, 0xAD
};

static void test_dirty_arena_patterns(void) {
    STRESS_SECTION("Dirty Arena Memory Patterns & Selector Cascades");

    for (size_t p = 0; p < sizeof(DIRTY_PATTERNS); p++) {
        uint8_t fill = DIRTY_PATTERNS[p];
        uint8_t arena_mem[65536];
        memset(arena_mem, fill, sizeof(arena_mem));

        Arena arena;
        arena_init(&arena, arena_mem, sizeof(arena_mem));

        /* JSON where only tier 2 is provided */
        const char *json_t2 = 
            "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
            "\"selector_catalog\": [{\"name\": \"aria_btn\", \"tier2_aria\": \"[role='button']\"}],"
            "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
            "{\"name\": \"step1\", \"action\": \"click\", \"selector\": \"aria_btn\"}"
            "]}]}";

        WebCacheSchema schema;
        WebCacheStatus st = web_cache_parse_json(&arena, json_t2, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse JSON with dirty fill succeeded");

        /* Validate schema: must not crash in is_checkout_slice or elsewhere */
        WebCacheStatus val_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(val_st == WEB_CACHE_OK, "Schema validation with dirty fill succeeded");

        /* Selector Resolution: must fall back to Tier 2 without wild pointers */
        WebCacheSelector *sel = &schema.selector_catalog[0];
        ByteSlice resolved = BYTE_SLICE_EMPTY;
        WebCacheStatus r_st = web_cache_resolve_selector(sel, 1, &resolved);
        STRESS_ASSERT(r_st == WEB_CACHE_OK, "Selector resolution returned OK");
        STRESS_ASSERT(!byte_slice_is_empty(resolved), "Resolved slice is non-empty");
        STRESS_ASSERT(resolved.length == strlen("[role='button']"), "Resolved slice length matches Tier 2");
        STRESS_ASSERT(memcmp(resolved.data, "[role='button']", resolved.length) == 0,
                      "Resolved slice data exactly matches Tier 2 ARIA");

        /* Verify unpopulated tiers are strictly empty byte slices */
        STRESS_ASSERT(byte_slice_is_empty(sel->tier1_data), "Tier 1 data is strictly empty");
        STRESS_ASSERT(byte_slice_is_empty(sel->tier3_css), "Tier 3 CSS is strictly empty");
        STRESS_ASSERT(byte_slice_is_empty(sel->tier4_xpath), "Tier 4 XPath is strictly empty");
        STRESS_ASSERT(sel->tier1_data.data == NULL, "Tier 1 data pointer is NULL");
        STRESS_ASSERT(sel->tier3_css.data == NULL, "Tier 3 CSS pointer is NULL");
        STRESS_ASSERT(sel->tier4_xpath.data == NULL, "Tier 4 XPath pointer is NULL");
    }
}

/* ------------------------------------------------------------------------- */
/* 2. All 16 Combinations of Selector Tiers with Dirty Memory                */
/* ------------------------------------------------------------------------- */
static void test_all_tier_combinations(void) {
    STRESS_SECTION("All 16 Combinations of Selector Tiers under Dirty Memory");

    const char *t1 = "\"tier1_id\": \"#btn-id\"";
    const char *t2 = "\"tier2_aria\": \"[role='button']\"";
    const char *t3 = "\"tier3_css\": \".btn-class\"";
    const char *t4 = "\"tier4_xpath\": \"//button[1]\"";

    for (int mask = 0; mask < 16; mask++) {
        uint8_t arena_mem[65536];
        memset(arena_mem, 0x5A, sizeof(arena_mem));

        Arena arena;
        arena_init(&arena, arena_mem, sizeof(arena_mem));

        char json_buf[4096];
        int pos = snprintf(json_buf, sizeof(json_buf),
                           "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                           "\"selector_catalog\": [{\"name\": \"test_sel\"");

        if (mask & 1) pos += snprintf(json_buf + pos, sizeof(json_buf) - pos, ", %s", t1);
        if (mask & 2) pos += snprintf(json_buf + pos, sizeof(json_buf) - pos, ", %s", t2);
        if (mask & 4) pos += snprintf(json_buf + pos, sizeof(json_buf) - pos, ", %s", t3);
        if (mask & 8) pos += snprintf(json_buf + pos, sizeof(json_buf) - pos, ", %s", t4);

        snprintf(json_buf + pos, sizeof(json_buf) - pos,
                 "}], \"workflows\": [{\"name\": \"wf\", \"steps\": ["
                 "{\"name\": \"s\", \"action\": \"click\", \"selector\": \"test_sel\"}"
                 "]}]}");

        WebCacheSchema schema;
        WebCacheStatus st = web_cache_parse_json(&arena, json_buf, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse tier combination JSON succeeded");

        WebCacheStatus v_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(v_st == WEB_CACHE_OK, "Schema validation succeeds across all tier mask combinations");

        /* Check fallback resolution order */
        WebCacheSelector *s = &schema.selector_catalog[0];
        ByteSlice res = BYTE_SLICE_EMPTY;
        WebCacheStatus r_st = web_cache_resolve_selector(s, 1, &res);

        if (mask & 1) {
            STRESS_ASSERT(r_st == WEB_CACHE_OK && byte_slice_equals(res, byte_slice_from_cstr("#btn-id")),
                          "Tier 1 resolved first");
        } else if (mask & 2) {
            STRESS_ASSERT(r_st == WEB_CACHE_OK && byte_slice_equals(res, byte_slice_from_cstr("[role='button']")),
                          "Tier 2 resolved second");
        } else if (mask & 4) {
            STRESS_ASSERT(r_st == WEB_CACHE_OK && byte_slice_equals(res, byte_slice_from_cstr(".btn-class")),
                          "Tier 3 resolved third");
        } else if (mask & 8) {
            STRESS_ASSERT(r_st == WEB_CACHE_OK && byte_slice_equals(res, byte_slice_from_cstr("//button[1]")),
                          "Tier 4 resolved fourth");
        } else {
            STRESS_ASSERT(r_st == WEB_CACHE_ERR_SCHEMA_DRIFT, "Schema drift returned when no tiers present");
        }
    }
}

/* ------------------------------------------------------------------------- */
/* 3. Omitted Workflow & Step Fields with Dirty Memory                       */
/* ------------------------------------------------------------------------- */
static void test_omitted_workflow_step_fields(void) {
    STRESS_SECTION("Omitted Workflow & Step Fields under Dirty Arena");

    uint8_t arena_mem[65536];
    memset(arena_mem, 0xAA, sizeof(arena_mem));

    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    /* Workflow with bare minimal fields: no description, no target_url, no version */
    const char *minimal_wf_json =
        "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
        "\"workflows\": [{"
        "  \"name\": \"bare_wf\","
        "  \"steps\": ["
        "    {\"name\": \"bare_step\", \"action\": \"navigate\"},"
        "    {\"name\": \"click_bare\", \"action\": \"click\"}"
        "  ]"
        "}]}";

    WebCacheSchema schema;
    WebCacheStatus st = web_cache_parse_json(&arena, minimal_wf_json, &schema);
    STRESS_ASSERT(st == WEB_CACHE_OK, "Parse bare workflow succeeded");
    STRESS_ASSERT(schema.workflow_count == 1, "Workflow count is 1");

    WebCacheWorkflow *wf = &schema.workflows[0];
    STRESS_ASSERT(byte_slice_is_empty(wf->description), "Omitted description is strictly empty");
    STRESS_ASSERT(byte_slice_is_empty(wf->target_url), "Omitted target_url is strictly empty");
    STRESS_ASSERT(byte_slice_is_empty(wf->version), "Omitted version is strictly empty");
    STRESS_ASSERT(wf->step_count == 2, "Step count is 2");

    WebCacheStep *s0 = &wf->steps[0];
    STRESS_ASSERT(byte_slice_is_empty(s0->value_payload), "Step 0 omitted value_payload is empty");
    STRESS_ASSERT(byte_slice_is_empty(s0->output_variable), "Step 0 omitted output_variable is empty");
    STRESS_ASSERT(s0->checkpoint_count == 0, "Step 0 checkpoint count is 0");

    WebCacheStep *s1 = &wf->steps[1];
    STRESS_ASSERT(byte_slice_is_empty(s1->selector.name), "Step 1 omitted selector name is empty");
    STRESS_ASSERT(byte_slice_is_empty(s1->selector.tier1_data), "Step 1 omitted tier1_data is empty");
    STRESS_ASSERT(s1->selector.tier1_data.data == NULL, "Step 1 tier1_data pointer is NULL");
}

/* ------------------------------------------------------------------------- */
/* 4. Binary Serialization/Deserialization with Dirty Arena Memory           */
/* ------------------------------------------------------------------------- */
static void test_binary_dirty_arena_roundtrip(void) {
    STRESS_SECTION("Binary Deserialization into Dirty Arena Memory");

    /* Create a valid schema in arena1 */
    uint8_t mem1[65536];
    memset(mem1, 0, sizeof(mem1));
    Arena arena1;
    arena_init(&arena1, mem1, sizeof(mem1));

    const char *orig_json =
        "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
        "\"selector_catalog\": ["
        "  {\"name\": \"pdp_btn\", \"tier2_aria\": \"[role='button']\", \"tier4_xpath\": \"//button\"}"
        "],"
        "\"workflows\": [{"
        "  \"name\": \"add_cart\","
        "  \"steps\": ["
        "    {\"name\": \"click_add\", \"action\": \"click\", \"selector\": \"pdp_btn\"}"
        "  ]"
        "}]}";

    WebCacheSchema orig_schema;
    WebCacheStatus st = web_cache_parse_json(&arena1, orig_json, &orig_schema);
    STRESS_ASSERT(st == WEB_CACHE_OK, "Original JSON parsed");

    uint8_t archive[65536];
    size_t archive_len = 0;
    st = web_cache_serialize_binary(&orig_schema, archive, sizeof(archive), &archive_len);
    STRESS_ASSERT(st == WEB_CACHE_OK, "Binary serialized");
    STRESS_ASSERT(archive_len > 0, "Binary archive length > 0");

    /* Now deserialize into an arena filled with dirty bytes */
    for (size_t p = 0; p < sizeof(DIRTY_PATTERNS); p++) {
        uint8_t fill = DIRTY_PATTERNS[p];
        uint8_t mem2[65536];
        memset(mem2, fill, sizeof(mem2));

        Arena arena2;
        arena_init(&arena2, mem2, sizeof(mem2));

        WebCacheSchema deser_schema;
        st = web_cache_deserialize_binary(&arena2, archive, archive_len, &deser_schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Binary deserialized cleanly into dirty arena");

        st = web_cache_validate_schema(&deser_schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Deserialized schema validated cleanly");

        /* Check selector catalog */
        STRESS_ASSERT(deser_schema.selector_count == 1, "Selector count == 1");
        WebCacheSelector *s = &deser_schema.selector_catalog[0];
        STRESS_ASSERT(byte_slice_is_empty(s->tier1_data), "Tier 1 is empty");
        STRESS_ASSERT(!byte_slice_is_empty(s->tier2_aria), "Tier 2 is populated");
        STRESS_ASSERT(byte_slice_is_empty(s->tier3_css), "Tier 3 is empty");
        STRESS_ASSERT(!byte_slice_is_empty(s->tier4_xpath), "Tier 4 is populated");

        /* Resolve selector */
        ByteSlice res = BYTE_SLICE_EMPTY;
        WebCacheStatus r_st = web_cache_resolve_selector(s, 1, &res);
        STRESS_ASSERT(r_st == WEB_CACHE_OK, "Selector resolution ok");
        STRESS_ASSERT(byte_slice_equals(res, byte_slice_from_cstr("[role='button']")),
                      "Resolved Tier 2 ARIA correctly");
    }
}

/* ------------------------------------------------------------------------- */
/* 5. Checkout Safety Gate Keyword Permutations with Dirty Arena             */
/* ------------------------------------------------------------------------- */
static void test_checkout_safety_keywords(void) {
    STRESS_SECTION("Checkout Safety Gate Detection under Dirty Arena");

    const char *triggers[] = {
        "checkout", "CHECKOUT", "Checkout", "proceed to checkout",
        "proceedToRetailCheckout", "PROCEEDTORETAILCHECKOUT",
        "buy now", "BUY NOW", "Buy Now", "buy-now", "BUY-NOW",
        "buynow", "BUYNOW"
    };

    for (size_t i = 0; i < sizeof(triggers)/sizeof(triggers[0]); i++) {
        uint8_t arena_mem[65536];
        memset(arena_mem, 0x5A, sizeof(arena_mem));
        Arena arena;
        arena_init(&arena, arena_mem, sizeof(arena_mem));

        /* Test 1: Trigger in selector name */
        char json_buf[2048];
        snprintf(json_buf, sizeof(json_buf),
                 "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                 "\"selector_catalog\": [{\"name\": \"%s\", \"tier2_aria\": \"[role='button']\"}],"
                 "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                 "{\"name\": \"s\", \"action\": \"click\", \"selector\": \"%s\"}"
                 "]}]}", triggers[i], triggers[i]);

        WebCacheSchema schema;
        WebCacheStatus st = web_cache_parse_json(&arena, json_buf, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse safety keyword in selector name");

        WebCacheStatus v_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(v_st == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Checkout safety gate caught prohibited keyword in selector name");

        /* Test 2: Trigger in step name */
        arena.offset = 0;
        snprintf(json_buf, sizeof(json_buf),
                 "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                 "\"selector_catalog\": [{\"name\": \"btn\", \"tier2_aria\": \"[role='button']\"}],"
                 "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                 "{\"name\": \"%s\", \"action\": \"click\", \"selector\": \"btn\"}"
                 "]}]}", triggers[i]);

        st = web_cache_parse_json(&arena, json_buf, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse safety keyword in step name");

        v_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(v_st == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Checkout safety gate caught prohibited keyword in step name");
    }
}

/* ------------------------------------------------------------------------- */
/* 6. Arena Recycling / Daemon Simulation                                    */
/* ------------------------------------------------------------------------- */
static void test_arena_recycling_daemon(void) {
    STRESS_SECTION("Arena Recycling & Repeated Allocation Cycle");

    uint8_t arena_mem[131072];
    /* Pre-fill with arbitrary junk */
    for (size_t i = 0; i < sizeof(arena_mem); i++) {
        arena_mem[i] = (uint8_t)(i * 7 + 13);
    }

    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    const char *json_cycle =
        "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
        "\"selector_catalog\": ["
        "  {\"name\": \"btn\", \"tier3_css\": \".cart-btn\"}"
        "],"
        "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
        "  {\"name\": \"s\", \"action\": \"click\", \"selector\": \"btn\"}"
        "]}]}";

    for (int cycle = 0; cycle < 50; cycle++) {
        /* Reset arena offset to simulate arena reuse across requests */
        arena.offset = 0;

        WebCacheSchema schema;
        WebCacheStatus st = web_cache_parse_json(&arena, json_cycle, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse JSON in recycled arena succeeded");

        WebCacheStatus v_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(v_st == WEB_CACHE_OK, "Validate schema in recycled arena succeeded");

        WebCacheSelector *s = &schema.selector_catalog[0];
        ByteSlice res = BYTE_SLICE_EMPTY;
        WebCacheStatus r_st = web_cache_resolve_selector(s, 1, &res);
        STRESS_ASSERT(r_st == WEB_CACHE_OK, "Resolve Tier 3 succeeded");
        STRESS_ASSERT(byte_slice_equals(res, byte_slice_from_cstr(".cart-btn")),
                      "Resolved Tier 3 CSS in recycled arena");
        STRESS_ASSERT(s->tier1_data.data == NULL, "Tier 1 data pointer strictly NULL in recycled arena");
        STRESS_ASSERT(s->tier2_aria.data == NULL, "Tier 2 ARIA pointer strictly NULL in recycled arena");
    }
}

/* ------------------------------------------------------------------------- */
/* 7. Boundary Length JSON Fuzzing                                           */
/* ------------------------------------------------------------------------- */
static void test_boundary_length_json(void) {
    STRESS_SECTION("Boundary Length String Payloads & JSON Buffers");

    uint8_t arena_mem[131072];
    memset(arena_mem, 0x5A, sizeof(arena_mem));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    /* String of 2047 'a's, 2048 'a's, 2049 'a's */
    size_t lengths[] = {2047, 2048, 2049, 4096};
    for (size_t l = 0; l < sizeof(lengths)/sizeof(lengths[0]); l++) {
        size_t len = lengths[l];
        char *big_str = malloc(len + 1);
        assert(big_str);
        memset(big_str, 'x', len);
        big_str[len] = '\0';

        char *json = malloc(len + 512);
        assert(json);
        snprintf(json, len + 512,
                 "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                 "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                 "{\"name\": \"s\", \"action\": \"fill\", \"value_payload\": \"%s\"}"
                 "]}]}", big_str);

        arena.offset = 0;
        WebCacheSchema schema;
        WebCacheStatus st = web_cache_parse_json(&arena, json, &schema);
        STRESS_ASSERT(st == WEB_CACHE_OK, "Parse large string payload succeeded");

        WebCacheStatus v_st = web_cache_validate_schema(&schema);
        STRESS_ASSERT(v_st == WEB_CACHE_OK, "Validate large string schema succeeded");

        free(big_str);
        free(json);
    }
}

int main(void) {
    printf("===============================================================================\n");
    printf("   EMPIRICAL CHALLENGER DEEP ADVERSARIAL STRESS HARNESS (M5 ITERATION 3)\n");
    printf("===============================================================================\n");

    test_dirty_arena_patterns();
    test_all_tier_combinations();
    test_omitted_workflow_step_fields();
    test_binary_dirty_arena_roundtrip();
    test_checkout_safety_keywords();
    test_arena_recycling_daemon();
    test_boundary_length_json();

    printf("\n===============================================================================\n");
    printf("   DEEP ADVERSARIAL STRESS TEST RESULTS\n");
    printf("===============================================================================\n");
    printf("  Total Invariants Tested : %d\n", g_tests_run);
    printf("  Passed                  : %d\n", g_tests_passed);
    printf("  Failed                  : %d\n", g_tests_failed);
    printf("  Pass Rate               : %.1f%%\n", (g_tests_run > 0) ? (100.0 * g_tests_passed / g_tests_run) : 0.0);
    printf("===============================================================================\n");

    return (g_tests_failed == 0) ? 0 : 1;
}

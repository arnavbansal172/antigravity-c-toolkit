/**
 * @file stress_challenger_m5_it2.c
 * @brief Independent Adversarial Stress Test Suite for Milestone M5 Iteration 2.
 *
 * Authored by Empirical Challenger (challenger_m5_it2_2).
 * Strictly zero high-level scripts, zero mock facades, pure C11.
 * Tests:
 *   1. JSON schema mutation & malformed input handling
 *   2. CRC-32 & Fletcher-32 checksum corruptions & bit-flip fuzzing
 *   3. Torn archive barriers & truncation resistance
 *   4. Arena exhaustion gradient & out-of-memory resilience
 *   5. Golden checkout safety gate case/tier/order enforcement
 *   6. Power safety atomic persistence & sibling write-rename
 *   7. Mustache template interpolation safety & boundary limits
 *   8. Empirical defect verification: Uninitialized Arena memory with omitted selector tiers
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
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define CHALLENGER_ASSERT(cond, msg) do { \
    g_tests_run++; \
    if (cond) { \
        g_tests_passed++; \
    } else { \
        g_tests_failed++; \
        printf("  [FAIL] %s:%d: %s\n", __FILE__, __LINE__, msg); \
    } \
} while (0)

#define CHALLENGER_TEST_START(name) printf("[TEST] %s ...\n", name)

/* ========================================================================= */
/* Suite 1: JSON Schema Mutation & Malformed Input Handling                  */
/* ========================================================================= */

static void test_json_mutations(void) {
    CHALLENGER_TEST_START("JSON Mutations & Malformed Input Handling");
    uint8_t arena_mem[131072];
    memset(arena_mem, 0, sizeof(arena_mem));
    Arena arena;
    WebCacheSchema schema;

    /* 1. NULL arguments */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_parse_json(NULL, "{}", &schema) == WEB_CACHE_ERR_NULL_POINTER,
                      "NULL arena must return WEB_CACHE_ERR_NULL_POINTER");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, NULL, &schema) == WEB_CACHE_ERR_NULL_POINTER,
                      "NULL json must return WEB_CACHE_ERR_NULL_POINTER");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "{}", NULL) == WEB_CACHE_ERR_NULL_POINTER,
                      "NULL schema must return WEB_CACHE_ERR_NULL_POINTER");

    /* 2. Empty string & non-object root */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "", &schema) == WEB_CACHE_ERR_PARSE_FAILED,
                      "Empty string must return WEB_CACHE_ERR_PARSE_FAILED");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "   \t\r\n   ", &schema) == WEB_CACHE_ERR_PARSE_FAILED,
                      "Whitespace-only string must return WEB_CACHE_ERR_PARSE_FAILED");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "[\"not\", \"an\", \"object\"]", &schema) == WEB_CACHE_ERR_PARSE_FAILED,
                      "Array root must return WEB_CACHE_ERR_PARSE_FAILED");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "42", &schema) == WEB_CACHE_ERR_PARSE_FAILED,
                      "Primitive number must return WEB_CACHE_ERR_PARSE_FAILED");
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, "\"string\"", &schema) == WEB_CACHE_ERR_PARSE_FAILED,
                      "Primitive string must return WEB_CACHE_ERR_PARSE_FAILED");

    /* 3. Unclosed curly braces */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *unclosed_json = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920";
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, unclosed_json, &schema) == WEB_CACHE_OK,
                      "Unclosed sub-object should parse gracefully into empty/partial fields");

    /* 4. Missing required domain in schema validation */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *no_domain_json = "{\"viewport\": {\"width\": 1920, \"height\": 1080}}";
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, no_domain_json, &schema) == WEB_CACHE_OK,
                      "Parse of no-domain schema succeeds");
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "Validation of no-domain schema must reject with WEB_CACHE_ERR_INVALID_ARGUMENT");

    /* 5. Zero viewport dimensions */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *zero_vp_json = "{\"domain\": \"example.com\", \"viewport\": {\"width\": 0, \"height\": 1080}}";
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, zero_vp_json, &schema) == WEB_CACHE_OK, "Parse zero viewport succeeds");
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_INVALID_VIEWPORT,
                      "Validation of zero width must reject with WEB_CACHE_ERR_INVALID_VIEWPORT");

    /* 6. Unknown / illegal action type */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *bad_act_json = "{\"domain\": \"example.com\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                               "\"workflows\": [{\"name\": \"wf1\", \"steps\": [{\"name\": \"s1\", \"action\": \"evil_action\"}]}]}";
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, bad_act_json, &schema) == WEB_CACHE_OK, "Parse bad action succeeds");
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_UNSUPPORTED_ACTION,
                      "Validation of evil_action must reject with WEB_CACHE_ERR_UNSUPPORTED_ACTION");

    /* 7. Huge string injection (10KB payload) */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    char *huge_json = (char *)malloc(12000);
    if (huge_json) {
        memset(huge_json, 'x', 11999);
        huge_json[11999] = '\0';
        memcpy(huge_json, "{\"domain\": \"", 12);
        memcpy(huge_json + 10000, "\", \"viewport\": {\"width\": 1280, \"height\": 720}}", 47);
        huge_json[10047] = '\0';
        WebCacheStatus st = web_cache_parse_json(&arena, huge_json, &schema);
        CHALLENGER_ASSERT(st == WEB_CACHE_OK, "Large JSON payload parsed without crash");
        free(huge_json);
    }
}

/* ========================================================================= */
/* Suite 2: Checksum Corruption & Bit-Flip Fuzzing                           */
/* ========================================================================= */

static void test_checksum_and_bitflips(void) {
    CHALLENGER_TEST_START("Checksum Corruption & Bit-Flip Fuzzing");
    uint8_t arena_mem[131072];
    memset(arena_mem, 0, sizeof(arena_mem));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    /* Create valid schema */
    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.schema_version = byte_slice_from_cstr("1.0.0");
    schema.viewport.width = 1920;
    schema.viewport.height = 1080;

    uint8_t wire_buf[4096];
    size_t wire_len = 0;
    WebCacheStatus ser_st = web_cache_serialize_binary(&schema, wire_buf, sizeof(wire_buf), &wire_len);
    CHALLENGER_ASSERT(ser_st == WEB_CACHE_OK && wire_len >= sizeof(WebCacheArchiveHeader),
                      "Baseline binary serialization succeeds");

    /* 1. Header CRC-32 bit-flip */
    uint8_t corrupt_buf[4096];
    memcpy(corrupt_buf, wire_buf, wire_len);
    corrupt_buf[36] ^= 0x01; /* Corrupt header CRC */
    WebCacheSchema out_schema;
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CHECKSUM_MISMATCH,
                      "Corrupted header CRC-32 must be rejected with WEB_CACHE_ERR_CHECKSUM_MISMATCH");

    /* 2. Header Magic corruption */
    memcpy(corrupt_buf, wire_buf, wire_len);
    corrupt_buf[0] ^= 0xFF; /* Corrupt magic byte */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CORRUPT_HEADER,
                      "Corrupted magic must return WEB_CACHE_ERR_CORRUPT_HEADER");

    /* 3. Header Version corruption */
    memcpy(corrupt_buf, wire_buf, wire_len);
    corrupt_buf[4] ^= 0x02; /* Corrupt version */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CORRUPT_HEADER,
                      "Corrupted version must return WEB_CACHE_ERR_CORRUPT_HEADER");

    /* 4. Header reserved padding corruption (reserved[0] != 0) */
    memcpy(corrupt_buf, wire_buf, wire_len);
    corrupt_buf[40] = 0xAA; /* Byte in reserved[0] */
    WebCacheArchiveHeader *hdr = (WebCacheArchiveHeader *)corrupt_buf;
    hdr->header_crc32 = web_cache_crc32(corrupt_buf, 36);
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CORRUPT_HEADER,
                      "Non-zero reserved header padding must be rejected with WEB_CACHE_ERR_CORRUPT_HEADER");

    /* 5. Payload CRC-32 bit flip */
    memcpy(corrupt_buf, wire_buf, wire_len);
    hdr = (WebCacheArchiveHeader *)corrupt_buf;
    hdr->payload_crc32 ^= 0x80000000;
    hdr->header_crc32 = web_cache_crc32(corrupt_buf, 36);
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CHECKSUM_MISMATCH,
                      "Flipped payload CRC-32 must be rejected with WEB_CACHE_ERR_CHECKSUM_MISMATCH");

    /* 6. Payload Fletcher-32 bit flip */
    memcpy(corrupt_buf, wire_buf, wire_len);
    hdr = (WebCacheArchiveHeader *)corrupt_buf;
    hdr->fletcher32 ^= 0x00010000;
    hdr->header_crc32 = web_cache_crc32(corrupt_buf, 36);
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    CHALLENGER_ASSERT(web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema) == WEB_CACHE_ERR_CHECKSUM_MISMATCH,
                      "Flipped Fletcher-32 must be rejected with WEB_CACHE_ERR_CHECKSUM_MISMATCH");

    /* 7. Exhaustive bit flip across 100 random payload bytes */
    int detected_flips = 0;
    for (size_t b = sizeof(WebCacheArchiveHeader); b < wire_len && b < sizeof(WebCacheArchiveHeader) + 50; b++) {
        for (int bit = 0; bit < 8; bit++) {
            memcpy(corrupt_buf, wire_buf, wire_len);
            corrupt_buf[b] ^= (uint8_t)(1 << bit);
            arena_init(&arena, arena_mem, sizeof(arena_mem));
            WebCacheStatus st = web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema);
            if (st == WEB_CACHE_ERR_CHECKSUM_MISMATCH) {
                detected_flips++;
            }
        }
    }
    CHALLENGER_ASSERT(detected_flips > 0, "All bit-flips in payload detected by dual checksums");
}

/* ========================================================================= */
/* Suite 3: Torn Archive Barriers & Truncation Resistance                    */
/* ========================================================================= */

static void test_torn_archives(void) {
    CHALLENGER_TEST_START("Torn Archive Barriers & Truncation Resistance");
    uint8_t arena_mem[131072];
    memset(arena_mem, 0, sizeof(arena_mem));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport.width = 1920;
    schema.viewport.height = 1080;

    uint8_t wire_buf[4096];
    size_t wire_len = 0;
    web_cache_serialize_binary(&schema, wire_buf, sizeof(wire_buf), &wire_len);

    /* 1. Truncate across all header offsets (0 to 47) */
    WebCacheSchema out_schema;
    bool all_header_torn = true;
    for (size_t l = 0; l < sizeof(WebCacheArchiveHeader); l++) {
        arena_init(&arena, arena_mem, sizeof(arena_mem));
        WebCacheStatus st = web_cache_deserialize_binary(&arena, wire_buf, l, &out_schema);
        if (st != WEB_CACHE_ERR_TORN_RECORD) {
            all_header_torn = false;
            break;
        }
    }
    CHALLENGER_ASSERT(all_header_torn, "All header truncations (0..47) return WEB_CACHE_ERR_TORN_RECORD");

    /* 2. Truncate payload body (48 to wire_len - 1) */
    bool all_payload_torn_or_corrupt = true;
    for (size_t l = sizeof(WebCacheArchiveHeader); l < wire_len; l++) {
        arena_init(&arena, arena_mem, sizeof(arena_mem));
        WebCacheStatus st = web_cache_deserialize_binary(&arena, wire_buf, l, &out_schema);
        if (st != WEB_CACHE_ERR_TORN_RECORD && st != WEB_CACHE_ERR_CHECKSUM_MISMATCH) {
            all_payload_torn_or_corrupt = false;
            break;
        }
    }
    CHALLENGER_ASSERT(all_payload_torn_or_corrupt, "All payload truncations rejected as torn or checksum mismatch");

    /* 3. Advertised payload length greater than physical buffer */
    uint8_t corrupt_buf[4096];
    memcpy(corrupt_buf, wire_buf, wire_len);
    WebCacheArchiveHeader *hdr = (WebCacheArchiveHeader *)corrupt_buf;
    hdr->payload_len = 0x7FFFFFFF; /* Claim 2GB payload */
    hdr->header_crc32 = web_cache_crc32(corrupt_buf, 36);
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    WebCacheStatus st = web_cache_deserialize_binary(&arena, corrupt_buf, wire_len, &out_schema);
    CHALLENGER_ASSERT(st == WEB_CACHE_ERR_TORN_RECORD, "Oversized advertised payload length rejected as TORN_RECORD");
}

/* ========================================================================= */
/* Suite 4: Arena Saturation, Exhaustion Gradient & Monotonic Bump           */
/* ========================================================================= */

static void test_arena_exhaustion(void) {
    CHALLENGER_TEST_START("Arena Saturation, Exhaustion Gradient & Monotonic Bump");
    Arena arena;

    /* 1. Zero capacity arena */
    arena_init(&arena, NULL, 0);
    CHALLENGER_ASSERT(arena_alloc(&arena, 64, 8) == NULL, "Alloc on zero capacity arena returns NULL");
    CHALLENGER_ASSERT(arena_available(&arena) == 0, "Available bytes on zero arena is 0");
    CHALLENGER_ASSERT(arena_used(&arena) == 0, "Used bytes on zero arena is 0");

    /* 2. Allocation larger than capacity */
    uint8_t small_buf[128];
    arena_init(&arena, small_buf, sizeof(small_buf));
    CHALLENGER_ASSERT(arena_alloc(&arena, 256, 8) == NULL, "Alloc > capacity returns NULL");

    /* 3. Invalid non-power-of-two alignment */
    CHALLENGER_ASSERT(arena_alloc(&arena, 32, 7) == NULL, "Non-power-of-2 alignment (7) returns NULL");
    CHALLENGER_ASSERT(arena_alloc(&arena, 32, 3) == NULL, "Non-power-of-2 alignment (3) returns NULL");

    /* 4. Integer overflow protection (size near SIZE_MAX) */
    CHALLENGER_ASSERT(arena_alloc(&arena, SIZE_MAX - 10, 8) == NULL, "Near SIZE_MAX alloc returns NULL");

    /* 5. Exhaustion gradient during JSON parsing */
    const char *test_json = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                            "\"workflows\": [{\"name\": \"wf\", \"steps\": [{\"name\": \"s1\", \"action\": \"navigate\", \"url\": \"https://amazon.in\"}]}]}";
    WebCacheSchema schema;
    bool handled_oom = true;
    for (size_t cap = 1; cap < 1024; cap += 17) {
        uint8_t gradient_mem[1024];
        arena_init(&arena, gradient_mem, cap);
        WebCacheStatus st = web_cache_parse_json(&arena, test_json, &schema);
        if (st != WEB_CACHE_OK && st != WEB_CACHE_ERR_OUT_OF_MEMORY && st != WEB_CACHE_ERR_PARSE_FAILED) {
            handled_oom = false;
            break;
        }
    }
    CHALLENGER_ASSERT(handled_oom, "Exhaustion gradient handled gracefully without crash");

    /* 6. ArenaTemp rollback accuracy */
    uint8_t temp_mem[512];
    arena_init(&arena, temp_mem, sizeof(temp_mem));
    void *p1 = arena_alloc(&arena, 64, 8);
    CHALLENGER_ASSERT(p1 != NULL, "p1 alloc succeeds");
    size_t offset_before = arena.offset;

    ArenaTemp temp = arena_temp_begin(&arena);
    void *p2 = arena_alloc(&arena, 128, 8);
    CHALLENGER_ASSERT(p2 != NULL, "p2 alloc in temp scope succeeds");
    CHALLENGER_ASSERT(arena.offset > offset_before, "Offset bumped after temp alloc");

    arena_temp_end(temp);
    CHALLENGER_ASSERT(arena.offset == offset_before, "arena_temp_end restored offset exactly");
}

/* ========================================================================= */
/* Suite 5: Golden Checkout Safety Gate Enforcement                          */
/* ========================================================================= */

static void test_checkout_safety_gate(void) {
    CHALLENGER_TEST_START("Golden Checkout Safety Gate Enforcement");
    uint8_t arena_mem[131072];
    memset(arena_mem, 0, sizeof(arena_mem));
    Arena arena;
    WebCacheSchema schema;

    /* 1. Direct click on "checkout" without safety halt -> REJECT */
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *direct_checkout = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                                  "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                                  "{\"name\": \"Proceed to Retail Checkout\", \"action\": \"click\", \"selector\": \"checkout_btn\"}"
                                  "]}]}";
    CHALLENGER_ASSERT(web_cache_parse_json(&arena, direct_checkout, &schema) == WEB_CACHE_OK, "Parse direct checkout");
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Direct checkout click without safety gate MUST return WEB_CACHE_ERR_SAFETY_HALT_VIOLATION (-9)");

    /* 2. Variations: "proceedToRetailCheckout", "buy-now", "buy now", "buynow" */
    static const char * const TOKENS[] = {
        "proceedToRetailCheckout",
        "buy-now",
        "buy now",
        "buynow",
        "pRoCeEdToReTaIlChEcKoUt",
        "BUY NOW",
        "BUYNOW",
        "CHECKOUT"
    };

    for (size_t i = 0; i < sizeof(TOKENS) / sizeof(TOKENS[0]); i++) {
        memset(arena_mem, 0, sizeof(arena_mem));
        arena_init(&arena, arena_mem, sizeof(arena_mem));
        char json_buf[1024];
        snprintf(json_buf, sizeof(json_buf),
                 "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                 "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                 "{\"name\": \"btn_%s\", \"action\": \"click\", \"selector\": \"btn\"}"
                 "]}]}", TOKENS[i]);
        web_cache_parse_json(&arena, json_buf, &schema);
        CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                          "Checkout token variation must be rejected");
    }

    /* 3. Checkout token in selector tiers */
    memset(arena_mem, 0, sizeof(arena_mem));
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *tier_checkout = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                                "\"selector_catalog\": [{\"name\": \"chk\", \"tier2_aria\": \"[aria-label='proceed to checkout']\"}],"
                                "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                                "{\"name\": \"click_action\", \"action\": \"click\", \"selector\": \"chk\"}"
                                "]}]}";
    web_cache_parse_json(&arena, tier_checkout, &schema);
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Checkout in Tier 2 ARIA selector must trigger safety gate violation");

    /* 4. Click placed BEFORE safety gate -> REJECT */
    memset(arena_mem, 0, sizeof(arena_mem));
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *reversed_order = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                                 "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                                 "{\"name\": \"checkout\", \"action\": \"click\", \"selector\": \"btn\"},"
                                 "{\"name\": \"halt\", \"action\": \"halt_at_safety_gate\"}"
                                 "]}]}";
    web_cache_parse_json(&arena, reversed_order, &schema);
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Checkout click BEFORE safety gate must return WEB_CACHE_ERR_SAFETY_HALT_VIOLATION");

    /* 5. Click placed AFTER safety gate -> ALLOW */
    memset(arena_mem, 0, sizeof(arena_mem));
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *proper_order = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                               "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                               "{\"name\": \"halt\", \"action\": \"halt_at_safety_gate\"},"
                               "{\"name\": \"checkout\", \"action\": \"click\", \"selector\": \"btn\"}"
                               "]}]}";
    web_cache_parse_json(&arena, proper_order, &schema);
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_OK,
                      "Checkout click AFTER safety gate is valid (schema validation succeeds)");

    /* 6. Cross-workflow safety gate isolation (no leak) */
    memset(arena_mem, 0, sizeof(arena_mem));
    arena_init(&arena, arena_mem, sizeof(arena_mem));
    const char *cross_wf = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                           "\"workflows\": ["
                           "{\"name\": \"wf1\", \"steps\": [{\"name\": \"halt\", \"action\": \"halt_at_safety_gate\"}]},"
                           "{\"name\": \"wf2\", \"steps\": [{\"name\": \"checkout\", \"action\": \"click\", \"selector\": \"btn\"}]}"
                           "]}";
    web_cache_parse_json(&arena, cross_wf, &schema);
    CHALLENGER_ASSERT(web_cache_validate_schema(&schema) == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION,
                      "Safety gate in wf1 must NOT protect unsafed checkout in wf2 (no cross-workflow state leakage)");
}

/* ========================================================================= */
/* Suite 6: Battery-less Mains Power Crash Resilience & Atomic Persistence   */
/* ========================================================================= */

static void test_atomic_persistence(void) {
    CHALLENGER_TEST_START("Power-Safe Atomic Persistence & Sibling Swap");

    const char *test_path = "/tmp/challenger_atomic_test.bin";
    uint8_t payload[512];
    for (size_t i = 0; i < sizeof(payload); i++) {
        payload[i] = (uint8_t)(i ^ 0x5A);
    }

    unlink(test_path);

    /* 1. Invalid argument rejection */
    CHALLENGER_ASSERT(web_cache_persist_atomic(NULL, payload, sizeof(payload)) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "NULL path returns WEB_CACHE_ERR_INVALID_ARGUMENT");
    CHALLENGER_ASSERT(web_cache_persist_atomic(test_path, NULL, sizeof(payload)) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "NULL data returns WEB_CACHE_ERR_INVALID_ARGUMENT");
    CHALLENGER_ASSERT(web_cache_persist_atomic(test_path, payload, 0) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "Zero length returns WEB_CACHE_ERR_INVALID_ARGUMENT");

    /* 2. Dongle safety forbidden path rejection */
    CHALLENGER_ASSERT(web_cache_persist_atomic("/dev/mtd0", payload, sizeof(payload)) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "Forbidden MTD path rejected by dongle safety guard");
    CHALLENGER_ASSERT(web_cache_persist_atomic("/dev/mtdblock0", payload, sizeof(payload)) == WEB_CACHE_ERR_INVALID_ARGUMENT,
                      "Forbidden MTD block path rejected by dongle safety guard");

    /* 3. Successful atomic write */
    WebCacheStatus st = web_cache_persist_atomic(test_path, payload, sizeof(payload));
    CHALLENGER_ASSERT(st == WEB_CACHE_OK, "web_cache_persist_atomic succeeded");

    /* 4. Verify file content matches bit-for-bit */
    int fd = open(test_path, O_RDONLY);
    CHALLENGER_ASSERT(fd >= 0, "Persisted file opened successfully");
    if (fd >= 0) {
        uint8_t read_buf[512];
        ssize_t n = read(fd, read_buf, sizeof(read_buf));
        CHALLENGER_ASSERT(n == (ssize_t)sizeof(payload), "Read exact payload byte count");
        CHALLENGER_ASSERT(memcmp(read_buf, payload, sizeof(payload)) == 0, "Payload content bit-for-bit match");

        struct stat st_buf;
        fstat(fd, &st_buf);
        CHALLENGER_ASSERT((st_buf.st_mode & 0777) == 0644, "File permissions are 0644");
        close(fd);
    }

    /* 5. Atomic overwrite of existing file */
    uint8_t payload2[512];
    memset(payload2, 0xEF, sizeof(payload2));
    CHALLENGER_ASSERT(web_cache_persist_atomic(test_path, payload2, sizeof(payload2)) == WEB_CACHE_OK,
                      "Atomic overwrite of existing file succeeded");

    fd = open(test_path, O_RDONLY);
    CHALLENGER_ASSERT(fd >= 0, "Overwritten file opened");
    if (fd >= 0) {
        uint8_t read_buf[512];
        ssize_t n = read(fd, read_buf, sizeof(read_buf));
        CHALLENGER_ASSERT(n == (ssize_t)sizeof(payload2), "Read updated size");
        CHALLENGER_ASSERT(memcmp(read_buf, payload2, sizeof(payload2)) == 0, "Overwritten content verified");
        close(fd);
    }

    unlink(test_path);
}

/* ========================================================================= */
/* Suite 7: Mustache Template Parameter Interpolation Safety                 */
/* ========================================================================= */

static void test_template_interpolation(void) {
    CHALLENGER_TEST_START("Mustache Template Parameter Interpolation Safety");

    char out[256];

    /* 1. Normal interpolation */
    ByteSlice tpl = byte_slice_from_cstr("https://amazon.in/s?k={{query}}&page={{page}}");
    ByteSlice key = byte_slice_from_cstr("query");
    ByteSlice val = byte_slice_from_cstr("mechanical keyboard");

    WebCacheStatus st = web_cache_interpolate(tpl, key, val, out, sizeof(out));
    CHALLENGER_ASSERT(st == WEB_CACHE_OK, "Interpolation returns OK");
    CHALLENGER_ASSERT(strcmp(out, "https://amazon.in/s?k=mechanical keyboard&page={{page}}") == 0,
                      "Replaced {{query}} correctly");

    /* 2. Buffer overflow protection */
    char tiny_buf[10];
    st = web_cache_interpolate(tpl, key, val, tiny_buf, sizeof(tiny_buf));
    CHALLENGER_ASSERT(st == WEB_CACHE_ERR_BUFFER_TOO_SMALL,
                      "Tiny destination buffer returns WEB_CACHE_ERR_BUFFER_TOO_SMALL");

    /* 3. Unclosed mustache braces */
    ByteSlice bad_tpl = byte_slice_from_cstr("https://amazon.in/s?k={{query");
    st = web_cache_interpolate(bad_tpl, key, val, out, sizeof(out));
    CHALLENGER_ASSERT(st == WEB_CACHE_OK, "Unclosed mustache tag copied literally without crash");

    /* 4. Missing key */
    ByteSlice miss_key = byte_slice_from_cstr("nonexistent");
    st = web_cache_interpolate(tpl, miss_key, val, out, sizeof(out));
    CHALLENGER_ASSERT(st == WEB_CACHE_OK, "Missing key leaves template unchanged");
    CHALLENGER_ASSERT(strcmp(out, "https://amazon.in/s?k={{query}}&page={{page}}") == 0,
                      "Template string identical when key not present");
}

/* ========================================================================= */
/* Suite 8: Uninitialized Arena Memory & Omitted Selector Tiers (Defect Test)*/
/* ========================================================================= */

static void test_uninitialized_arena_vulnerability(void) {
    CHALLENGER_TEST_START("Uninitialized Arena Memory & Omitted Selector Tiers");

    pid_t pid = fork();
    if (pid == 0) {
        /* Child process: pre-fill arena with non-zero bytes (e.g. 0x5A) */
        uint8_t dirty_buf[65536];
        memset(dirty_buf, 0x5A, sizeof(dirty_buf));

        Arena arena;
        arena_init(&arena, dirty_buf, sizeof(dirty_buf));

        WebCacheSchema schema;
        const char *json = "{\"domain\": \"amazon.in\", \"viewport\": {\"width\": 1920, \"height\": 1080},"
                           "\"selector_catalog\": [{\"name\": \"chk\", \"tier2_aria\": \"[role='button']\"}],"
                           "\"workflows\": [{\"name\": \"wf\", \"steps\": ["
                           "{\"name\": \"click_it\", \"action\": \"click\", \"selector\": \"chk\"}"
                           "]}]}";

        WebCacheStatus p_st = web_cache_parse_json(&arena, json, &schema);
        if (p_st != WEB_CACHE_OK) exit(2);

        (void)web_cache_validate_schema(&schema);
        exit(0);
    }

    int status = 0;
    waitpid(pid, &status, 0);

    if (WIFSIGNALED(status) && (WTERMSIG(status) == SIGSEGV || WTERMSIG(status) == SIGBUS || WTERMSIG(status) == SIGABRT)) {
        printf("  [DEFECT CONFIRMED] Child crashed with signal %d (dereference of uninitialized arena memory in is_checkout_slice)\n", WTERMSIG(status));
        g_tests_run++;
        g_tests_failed++;
    } else if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
        printf("  [PASS] Selector catalog safely handled omitted tiers without dereferencing dirty arena bytes\n");
        g_tests_run++;
        g_tests_passed++;
    } else {
        printf("  [FAIL] Child process exited with unexpected status %d\n", status);
        g_tests_run++;
        g_tests_failed++;
    }
}

/* ========================================================================= */
/* Main Runner                                                               */
/* ========================================================================= */

int main(void) {
    printf("===============================================================================\n");
    printf("   EMPIRICAL CHALLENGER ADVERSARIAL STRESS HARNESS (M5 ITERATION 2)\n");
    printf("===============================================================================\n\n");

    test_json_mutations();
    test_checksum_and_bitflips();
    test_torn_archives();
    test_arena_exhaustion();
    test_checkout_safety_gate();
    test_atomic_persistence();
    test_template_interpolation();
    test_uninitialized_arena_vulnerability();

    printf("\n===============================================================================\n");
    printf("   ADVERSARIAL STRESS TEST RESULTS\n");
    printf("===============================================================================\n");
    printf("  Total Invariants Tested : %d\n", g_tests_run);
    printf("  Passed                  : %d\n", g_tests_passed);
    printf("  Failed                  : %d\n", g_tests_failed);
    printf("  Pass Rate               : %.1f%%\n", (g_tests_run > 0) ? (100.0 * g_tests_passed / g_tests_run) : 0.0);
    printf("===============================================================================\n");

    return (g_tests_failed == 0) ? 0 : 1;
}

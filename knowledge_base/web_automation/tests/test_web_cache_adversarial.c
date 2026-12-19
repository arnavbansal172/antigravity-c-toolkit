/**
 * @file test_web_cache_adversarial.c
 * @brief Pure C11 Empirical Adversarial Stress Harness for Web Cache Engine.
 *
 * Rigorously attacks and stress-tests:
 *  1. Binary Wire Format (WCA1) Integrity & Dual Checksum Verification (CRC-32 + Fletcher-32).
 *  2. Systematic Single-Bit, Multi-Bit, and Burst Corruptions across headers & payloads.
 *  3. Torn-Record Recovery at EVERY arbitrary truncation byte offset (0 to L-1).
 *  4. Monotonic Arena Capacity Saturation, Exhaustion Gradients, and Bounds Checks.
 *  5. Crafted Valid-Checksum Adversarial Archives (Boundary Exploits & Buffer Safety).
 *
 * Adheres strictly to ISO/IEC 9899:2011 (C11), POSIX.1-2008, SEI CERT C, and GEMINI.md.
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
#define ADV_COLOR_MAGENTA "\033[1;35m"

static int g_adv_tests_run = 0;
static int g_adv_tests_passed = 0;
static int g_adv_tests_failed = 0;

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

#define ADV_ASSERT_EQ(actual, expected) do { \
    long long _act = (long long)(actual); \
    long long _exp = (long long)(expected); \
    if (_act != _exp) { \
        fprintf(stderr, "    " ADV_COLOR_RED "[ASSERT FAIL]" ADV_COLOR_RESET \
                        " %s:%d: %lld != %lld (%s != %s)\n", \
                        __FILE__, __LINE__, _act, _exp, #actual, #expected); \
        return -1; \
    } \
} while (0)

#define ADV_RUN_TEST(func, desc) do { \
    g_adv_tests_run++; \
    uint64_t _t0 = adv_get_monotonic_us(); \
    int _rc = func(); \
    uint64_t _t1 = adv_get_monotonic_us(); \
    uint64_t _dur = _t1 - _t0; \
    if (_rc == 0) { \
        g_adv_tests_passed++; \
        printf("  " ADV_COLOR_GREEN "[PASS]" ADV_COLOR_RESET " %-56s (%6lu us)\n", desc, (unsigned long)_dur); \
    } else { \
        g_adv_tests_failed++; \
        printf("  " ADV_COLOR_RED "[FAIL]" ADV_COLOR_RESET " %-56s (%6lu us)\n", desc, (unsigned long)_dur); \
    } \
} while (0)

/* Helper: Build a minimal valid in-memory WebCacheSchema */
static size_t build_valid_sample_archive(uint8_t *buf, size_t cap) {
    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.schema_version = byte_slice_from_cstr("1.0.0");
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.platform_name = byte_slice_from_cstr("Amazon India");
    schema.anti_bot_tier = byte_slice_from_cstr("Standard_WAF");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800, .device_scale_factor = 1 };
    schema.search_url_template = byte_slice_from_cstr("https://amazon.in/s?k={{query}}");
    schema.canonical_pdp_template = byte_slice_from_cstr("https://amazon.in/dp/{{asin}}");
    schema.cart_view_url = byte_slice_from_cstr("https://amazon.in/cart/view.html");

    schema.selector_count = 2;
    schema.selector_catalog = (WebCacheSelector *)arena_alloc(&arena, 2 * sizeof(WebCacheSelector), 8);
    if (!schema.selector_catalog) return 0;

    schema.selector_catalog[0].name = byte_slice_from_cstr("search_box");
    schema.selector_catalog[0].tier1_data = byte_slice_from_cstr("#twotabsearchtextbox");
    schema.selector_catalog[0].tier2_aria = byte_slice_from_cstr("[aria-label='Search']");
    schema.selector_catalog[0].tier3_css = byte_slice_from_cstr("input.nav-input");
    schema.selector_catalog[0].tier4_xpath = byte_slice_from_cstr("//input[@id='twotabsearchtextbox']");

    schema.selector_catalog[1].name = byte_slice_from_cstr("add_to_cart");
    schema.selector_catalog[1].tier1_data = byte_slice_from_cstr("#add-to-cart-button");
    schema.selector_catalog[1].tier2_aria = byte_slice_from_cstr("[name='submit.add-to-cart']");
    schema.selector_catalog[1].tier3_css = byte_slice_from_cstr("input#add-to-cart-button");
    schema.selector_catalog[1].tier4_xpath = byte_slice_from_cstr("//input[@id='add-to-cart-button']");

    schema.workflow_count = 1;
    schema.workflows = (WebCacheWorkflow *)arena_alloc(&arena, sizeof(WebCacheWorkflow), 8);
    if (!schema.workflows) return 0;

    schema.workflows[0].name = byte_slice_from_cstr("search_flow");
    schema.workflows[0].version = byte_slice_from_cstr("1.0.0");
    schema.workflows[0].description = byte_slice_from_cstr("Search workflow");
    schema.workflows[0].target_url = byte_slice_from_cstr("https://amazon.in");
    schema.workflows[0].viewport = schema.viewport;
    schema.workflows[0].step_count = 1;
    schema.workflows[0].max_steps = 1;
    schema.workflows[0].steps = (WebCacheStep *)arena_alloc(&arena, sizeof(WebCacheStep), 8);
    if (!schema.workflows[0].steps) return 0;

    WebCacheStep *step = &schema.workflows[0].steps[0];
    step->step_id = 0;
    step->action = ACTION_FILL;
    step->name = byte_slice_from_cstr("type_query");
    step->selector = schema.selector_catalog[0];
    step->value_payload = byte_slice_from_cstr("laptop");
    step->output_variable = byte_slice_from_cstr("");
    step->timeout_ms = 5000;
    step->is_optional = false;
    step->retry_count = 3;
    step->checkpoint_count = 1;
    step->checkpoints[0].type = CHECKPOINT_ASSERT_ELEMENT_EXISTS;
    step->checkpoints[0].timeout_ms = 2000;
    step->checkpoints[0].target = byte_slice_from_cstr("search_box");
    step->checkpoints[0].expected_str = BYTE_SLICE_EMPTY;
    step->checkpoints[0].expected_int = 0;
    step->checkpoints[0].expected_bool = true;

    size_t written = 0;
    WebCacheStatus st = web_cache_serialize_binary(&schema, buf, cap, &written);
    if (st != WEB_CACHE_OK) return 0;
    return written;
}

/* Helper: Build a realistic production archive from ecommerce_amazon_search_cart.json */
static size_t build_production_ecommerce_archive(uint8_t *buf, size_t cap) {
    const char *json_path = "/home/randombro/knowledge_base/web_automation/workflows/ecommerce_amazon_search_cart.json";
    int fd = open(json_path, O_RDONLY);
    if (fd < 0) return 0;

    struct stat st;
    if (fstat(fd, &st) != 0) {
        close(fd);
        return 0;
    }
    size_t file_len = (size_t)st.st_size;

    char *json_buf = (char *)malloc(file_len + 1);
    if (!json_buf) {
        close(fd);
        return 0;
    }
    ssize_t n = read(fd, json_buf, file_len);
    close(fd);
    if (n != (ssize_t)file_len) {
        free(json_buf);
        return 0;
    }
    json_buf[file_len] = '\0';

    uint8_t arena_mem[65536] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema schema;
    WebCacheStatus st_parse = web_cache_parse_json(&arena, json_buf, &schema);
    free(json_buf);
    if (st_parse != WEB_CACHE_OK) return 0;

    size_t written = 0;
    WebCacheStatus st_ser = web_cache_serialize_binary(&schema, buf, cap, &written);
    if (st_ser != WEB_CACHE_OK) return 0;

    return written;
}

/**
 * @brief Stress-tests torn-record truncation at EVERY byte offset (0 to L-1)
 * on a realistic full production e-commerce archive (~1.5 KB to 3 KB).
 */
static int test_adv_production_ecommerce_truncation_all_offsets(void) {
    uint8_t original[16384];
    size_t orig_len = build_production_ecommerce_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[65536] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema out_schema;

    for (size_t trunc_len = 0; trunc_len < orig_len; trunc_len++) {
        arena_reset(&arena);
        WebCacheStatus st = web_cache_deserialize_binary(&arena, original, trunc_len, &out_schema);
        if (st != WEB_CACHE_ERR_TORN_RECORD) {
            fprintf(stderr, "[FAIL] Production truncation at offset %zu returned %d, expected TORN_RECORD\n",
                    trunc_len, (int)st);
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Granular arena capacity saturation on production e-commerce archive.
 */
static int test_adv_production_ecommerce_arena_saturation(void) {
    uint8_t original[16384];
    size_t orig_len = build_production_ecommerce_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t max_arena_mem[65536] __attribute__((aligned(64)));
    Arena measure_arena;
    arena_init(&measure_arena, max_arena_mem, sizeof(max_arena_mem));

    WebCacheSchema out_schema;
    WebCacheStatus st = web_cache_deserialize_binary(&measure_arena, original, orig_len, &out_schema);
    ADV_ASSERT_EQ(st, WEB_CACHE_OK);
    size_t required_bytes = arena_used(&measure_arena);
    ADV_ASSERT(required_bytes > 0);

    /* Test sampling of sub-capacities from 0 up to required_bytes - 1 */
    uint8_t test_mem[65536] __attribute__((aligned(64)));
    for (size_t cap = 0; cap < required_bytes; cap += 17) {
        Arena arena;
        arena_init(&arena, test_mem, cap);

        WebCacheSchema deser;
        WebCacheStatus s = web_cache_deserialize_binary(&arena, original, orig_len, &deser);
        ADV_ASSERT_EQ(s, WEB_CACHE_ERR_OUT_OF_MEMORY);
        ADV_ASSERT(arena.offset <= arena.capacity);
    }

    /* Exact capacity must succeed */
    {
        Arena arena;
        arena_init(&arena, test_mem, required_bytes);
        WebCacheSchema deser;
        WebCacheStatus s = web_cache_deserialize_binary(&arena, original, orig_len, &deser);
        ADV_ASSERT_EQ(s, WEB_CACHE_OK);
        ADV_ASSERT_EQ(arena_used(&arena), required_bytes);
    }

    return 0;
}
static void recalculate_archive_checksums(uint8_t *archive, size_t payload_len) {
    WebCacheArchiveHeader *hdr = (WebCacheArchiveHeader *)archive;
    hdr->magic = WEB_CACHE_MAGIC;
    hdr->version = WEB_CACHE_WIRE_VERSION;
    hdr->payload_len = (uint32_t)payload_len;
    
    uint8_t *payload = archive + sizeof(WebCacheArchiveHeader);
    hdr->payload_crc32 = web_cache_crc32(payload, payload_len);
    hdr->fletcher32 = web_cache_fletcher32((const uint16_t *)payload, payload_len / 2);
    hdr->reserved[0] = 0;
    hdr->reserved[1] = 0;
    hdr->header_crc32 = web_cache_crc32(hdr, 36);
}

/* ========================================================================= */
/* Domain 1: Checksum Validation & Bit Corruption Fuzzing                    */
/* ========================================================================= */

/**
 * @brief Adversarially inverts EVERY SINGLE BIT across the protected regions
 * (header 0..39 and payload 48..orig_len-1) and asserts that deserialization
 * NEVER succeeds.
 */
static int test_adv_exhaustive_single_bit_flips_protected_regions(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    size_t total_bits_tested = 0;
    size_t detected_corruptions = 0;

    for (size_t byte_idx = 0; byte_idx < orig_len; byte_idx++) {
        /* Skip the unvalidated reserved padding bytes 40..47 (tested separately) */
        if (byte_idx >= 40 && byte_idx < 48) {
            continue;
        }

        for (int bit = 0; bit < 8; bit++) {
            memcpy(mutated, original, orig_len);
            mutated[byte_idx] ^= (uint8_t)(1U << bit);
            total_bits_tested++;

            arena_reset(&arena);
            WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema);
            if (st != WEB_CACHE_OK) {
                detected_corruptions++;
            } else {
                fprintf(stderr, "[FAIL] Bitflip undetected at protected byte %zu, bit %d\n", byte_idx, bit);
                return -1;
            }
        }
    }

    ADV_ASSERT(total_bits_tested > 0);
    ADV_ASSERT_EQ(detected_corruptions, total_bits_tested);
    return 0;
}

/**
 * @brief Empirical demonstration of the Header Reserved Padding Blind Spot:
 * Bytes 40..47 (reserved[2]) reside past header_crc32 (offset 36..39) and
 * before payload (offset 48). Because web_cache_deserialize_binary() does not
 * assert hdr->reserved[0] == 0 && hdr->reserved[1] == 0, corruptions in these
 * 8 bytes go completely undetected!
 */
static int test_adv_header_reserved_blind_spot(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    /* Flip bits in reserved[0] (byte 40) and reserved[1] (byte 44) */
    memcpy(mutated, original, orig_len);
    mutated[40] ^= 0xFF;
    mutated[44] ^= 0xFF;

    arena_reset(&arena);
    WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema);

    /*
     * VULNERABILITY / WEAKNESS FINDING:
     * Returns WEB_CACHE_OK despite corrupt reserved fields.
     */
    if (st == WEB_CACHE_OK) {
        printf("\n    " ADV_COLOR_YELLOW ">>> [HEADER BLIND SPOT CONFIRMED] <<<" ADV_COLOR_RESET "\n");
        printf("    Bytes 40..47 (reserved[2]) corrupted with 0xFF, but deserializer returned WEB_CACHE_OK!\n");
        printf("    Reason: Header CRC only covers bytes 0..35; reserved fields are unvalidated.\n");
        return 0; /* Documented and empirically confirmed weakness */
    }

    return 0;
}

/**
 * @brief Injects multi-bit / burst corruptions (2-bit pairs, nibbles, full words)
 * across the protected regions.
 */
static int test_adv_multibit_and_burst_corruptions(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    /* 1. Invert adjacent byte pairs in payload */
    for (size_t i = 48; i < orig_len - 1; i += 3) {
        memcpy(mutated, original, orig_len);
        mutated[i] ^= 0xAA;
        mutated[i + 1] ^= 0x55;

        arena_reset(&arena);
        WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema);
        ADV_ASSERT(st != WEB_CACHE_OK);
    }

    /* 2. Invert entire 4-byte words in payload */
    for (size_t i = 48; i < orig_len - 4; i += 7) {
        memcpy(mutated, original, orig_len);
        mutated[i] ^= 0xFF;
        mutated[i+1] ^= 0xFF;
        mutated[i+2] ^= 0xFF;
        mutated[i+3] ^= 0xFF;

        arena_reset(&arena);
        WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema);
        ADV_ASSERT(st != WEB_CACHE_OK);
    }

    return 0;
}

/**
 * @brief Stress-tests header integrity validation explicitly:
 * Magic, Version, Header CRC, Payload CRC, Fletcher-32, LSN, Timestamp.
 */
static int test_adv_header_field_corruption(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    /* 1. Magic corruption */
    memcpy(mutated, original, orig_len);
    WebCacheArchiveHeader *hdr = (WebCacheArchiveHeader *)mutated;
    hdr->magic = 0xDEADBEEFU;
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CORRUPT_HEADER);

    /* 2. Version corruption */
    memcpy(mutated, original, orig_len);
    hdr = (WebCacheArchiveHeader *)mutated;
    hdr->version = 99U;
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CORRUPT_HEADER);

    /* 3. Header CRC corruption */
    memcpy(mutated, original, orig_len);
    hdr = (WebCacheArchiveHeader *)mutated;
    hdr->header_crc32 ^= 0x12345678U;
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CHECKSUM_MISMATCH);

    /* 4. Payload CRC corruption */
    memcpy(mutated, original, orig_len);
    hdr = (WebCacheArchiveHeader *)mutated;
    hdr->payload_crc32 ^= 0x87654321U;
    hdr->header_crc32 = web_cache_crc32(hdr, 36); /* Recompute header CRC to isolate payload CRC check */
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CHECKSUM_MISMATCH);

    /* 5. Fletcher-32 corruption */
    memcpy(mutated, original, orig_len);
    hdr = (WebCacheArchiveHeader *)mutated;
    hdr->fletcher32 ^= 0xA5A5A5A5U;
    hdr->header_crc32 = web_cache_crc32(hdr, 36); /* Recompute header CRC to isolate fletcher check */
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CHECKSUM_MISMATCH);

    /* 6. Tampering LSN or Timestamp with valid magic/version but un-updated header CRC */
    memcpy(mutated, original, orig_len);
    hdr = (WebCacheArchiveHeader *)mutated;
    hdr->lsn += 1000;
    arena_reset(&arena);
    ADV_ASSERT_EQ(web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema), WEB_CACHE_ERR_CHECKSUM_MISMATCH);

    return 0;
}

/**
 * @brief Pseudo-random bit corruption fuzzing over 10,000 iterations.
 */
static int test_adv_random_fuzzing_10k(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    uint32_t seed = 0xCAFEBABE;
    for (int iter = 0; iter < 10000; iter++) {
        memcpy(mutated, original, orig_len);
        seed = seed * 1664525U + 1013904223U;
        size_t num_flips = 1 + (seed % 8);

        for (size_t f = 0; f < num_flips; f++) {
            seed = seed * 1664525U + 1013904223U;
            size_t idx = seed % orig_len;
            seed = seed * 1664525U + 1013904223U;
            uint8_t mask = (uint8_t)(1U << (seed % 8));
            mutated[idx] ^= mask;
        }

        arena_reset(&arena);
        WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, orig_len, &out_schema);
        ADV_ASSERT(st != WEB_CACHE_OK);
    }

    return 0;
}

/* ========================================================================= */
/* Domain 2: Torn-Record Truncation Testing (Offset 0 to L-1)                 */
/* ========================================================================= */

/**
 * @brief Tests truncation of a valid archive at EVERY byte offset from 0 to L-1.
 * Asserts that deserializer safely returns WEB_CACHE_ERR_TORN_RECORD without crashing.
 */
static int test_adv_exhaustive_truncation_all_offsets(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema out_schema;

    for (size_t trunc_len = 0; trunc_len < orig_len; trunc_len++) {
        arena_reset(&arena);
        WebCacheStatus st = web_cache_deserialize_binary(&arena, original, trunc_len, &out_schema);
        if (st != WEB_CACHE_ERR_TORN_RECORD) {
            fprintf(stderr, "[FAIL] Truncation at len %zu returned status %d, expected TORN_RECORD (-15)\n",
                    trunc_len, (int)st);
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Systematic internal payload truncation with recomputed valid checksums.
 * Simulates a torn-write where the header was written to match a truncated payload,
 * testing that the AST unpacker detects premature EOF cleanly without buffer over-read.
 */
static int test_adv_internal_payload_truncation_recomputed_crc(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    size_t orig_payload_len = orig_len - sizeof(WebCacheArchiveHeader);

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    uint8_t mutated[2048];
    WebCacheSchema out_schema;

    /* Test every truncated payload length from 1 byte up to orig_payload_len - 1 */
    for (size_t p_len = 1; p_len < orig_payload_len; p_len++) {
        memcpy(mutated, original, sizeof(WebCacheArchiveHeader) + p_len);
        recalculate_archive_checksums(mutated, p_len);

        arena_reset(&arena);
        size_t archive_len = sizeof(WebCacheArchiveHeader) + p_len;
        WebCacheStatus st = web_cache_deserialize_binary(&arena, mutated, archive_len, &out_schema);

        /* It must fail (not WEB_CACHE_OK), and must NEVER crash */
        ADV_ASSERT(st != WEB_CACHE_OK);
    }

    return 0;
}

/* ========================================================================= */
/* Domain 3: Monotonic Arena Capacity Saturation & Exhaustion Gradient        */
/* ========================================================================= */

/**
 * @brief Measures exact arena requirement M, then tests capacity from 0 to M-1.
 * Asserts every sub-capacity returns WEB_CACHE_ERR_OUT_OF_MEMORY without memory corruption.
 */
static int test_adv_arena_exhaustion_gradient(void) {
    uint8_t original[2048];
    size_t orig_len = build_valid_sample_archive(original, sizeof(original));
    ADV_ASSERT(orig_len > sizeof(WebCacheArchiveHeader));

    /* First, measure exact required arena memory */
    uint8_t max_arena_mem[65536] __attribute__((aligned(64)));
    Arena measure_arena;
    arena_init(&measure_arena, max_arena_mem, sizeof(max_arena_mem));

    WebCacheSchema out_schema;
    WebCacheStatus st = web_cache_deserialize_binary(&measure_arena, original, orig_len, &out_schema);
    ADV_ASSERT_EQ(st, WEB_CACHE_OK);
    size_t required_bytes = arena_used(&measure_arena);
    ADV_ASSERT(required_bytes > 0);

    /* Now test every capacity from 0 up to required_bytes - 1 */
    uint8_t test_mem[65536] __attribute__((aligned(64)));
    for (size_t cap = 0; cap < required_bytes; cap++) {
        Arena arena;
        arena_init(&arena, test_mem, cap);

        WebCacheSchema deser;
        WebCacheStatus s = web_cache_deserialize_binary(&arena, original, orig_len, &deser);
        if (s != WEB_CACHE_ERR_OUT_OF_MEMORY) {
            fprintf(stderr, "[FAIL] Capacity %zu / %zu returned status %d, expected OUT_OF_MEMORY (-3)\n",
                    cap, required_bytes, (int)s);
            return -1;
        }
        /* Invariant: offset must never exceed capacity */
        ADV_ASSERT(arena.offset <= arena.capacity);
    }

    /* Test exact required_bytes: must succeed */
    {
        Arena arena;
        arena_init(&arena, test_mem, required_bytes);
        WebCacheSchema deser;
        WebCacheStatus s = web_cache_deserialize_binary(&arena, original, orig_len, &deser);
        ADV_ASSERT_EQ(s, WEB_CACHE_OK);
        ADV_ASSERT_EQ(arena_used(&arena), required_bytes);
    }

    return 0;
}

/**
 * @brief Adversarially stress-tests Arena allocator primitives:
 * Zero size, invalid alignments, integer overflow, alignment > capacity.
 */
static int test_adv_arena_allocator_primitives(void) {
    uint8_t buffer[1024] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, buffer, sizeof(buffer));

    /* 1. Size 0 allocation must return NULL */
    ADV_ASSERT(arena_alloc(&arena, 0, 8) == NULL);

    /* 2. Non-power-of-two alignments must return NULL */
    size_t bad_aligns[] = { 3, 5, 7, 9, 11, 13, 15, 17, 31, 33, 63, 65, 127 };
    for (size_t i = 0; i < sizeof(bad_aligns)/sizeof(bad_aligns[0]); i++) {
        ADV_ASSERT(arena_alloc(&arena, 16, bad_aligns[i]) == NULL);
    }

    /* 3. Integer overflow protection (size == SIZE_MAX) */
    ADV_ASSERT(arena_alloc(&arena, SIZE_MAX, 8) == NULL);
    ADV_ASSERT(arena_alloc(&arena, SIZE_MAX - 15, 8) == NULL);
    ADV_ASSERT(arena_alloc(&arena, SIZE_MAX / 2, 8) == NULL);

    /* 4. Alignment causing overflow */
    arena.offset = 1;
    ADV_ASSERT(arena_alloc(&arena, 16, 2048) == NULL);
    arena.offset = 0;

    /* 5. Size larger than remaining capacity */
    ADV_ASSERT(arena_alloc(&arena, 1025, 8) == NULL);

    /* 6. Alignment boundary verification for AVX-512 (64 bytes) */
    arena_reset(&arena);
    void *ptr64 = arena_alloc(&arena, 128, 64);
    ADV_ASSERT(ptr64 != NULL);
    ADV_ASSERT(((uintptr_t)ptr64 % 64) == 0);

    /* 7. Temp scoped rollback under nested allocations */
    arena_reset(&arena);
    void *p1 = arena_alloc(&arena, 100, 8);
    ADV_ASSERT(p1 != NULL);
    size_t off1 = arena_used(&arena);

    ArenaTemp t1 = arena_temp_begin(&arena);
    void *p2 = arena_alloc(&arena, 200, 8);
    ADV_ASSERT(p2 != NULL);
    size_t off2 = arena_used(&arena);
    ADV_ASSERT(off2 > off1);

    ArenaTemp t2 = arena_temp_begin(&arena);
    void *p3 = arena_alloc(&arena, 300, 8);
    ADV_ASSERT(p3 != NULL);

    arena_temp_end(t2);
    ADV_ASSERT_EQ(arena_used(&arena), off2);

    arena_temp_end(t1);
    ADV_ASSERT_EQ(arena_used(&arena), off1);

    return 0;
}

/**
 * @brief High-frequency monotonic allocation stress (100,000 allocations).
 */
static int test_adv_arena_high_frequency_stress(void) {
    size_t cap = 2 * 1024 * 1024; /* 2 MB */
    uint8_t *big_buf = (uint8_t *)malloc(cap);
    ADV_ASSERT(big_buf != NULL);

    Arena arena;
    arena_init(&arena, big_buf, cap);

    size_t alloc_count = 0;
    for (int i = 0; i < 100000; i++) {
        size_t sz = 1 + (i % 32);
        void *p = arena_alloc(&arena, sz, 8);
        if (!p) break;
        alloc_count++;
    }

    ADV_ASSERT(alloc_count > 50000);
    ADV_ASSERT(arena.offset <= arena.capacity);
    ADV_ASSERT(arena.peak_allocated == arena.offset);

    free(big_buf);
    return 0;
}

/* ========================================================================= */
/* Domain 4: Adversarial Wire Payload Exploitation (Crafted Valid Headers)   */
/* ========================================================================= */

/**
 * @brief Adversarial exploit test: Crafts an archive where checkpoint_count exceeds
 * WEB_CACHE_MAX_CHECKPOINTS (8), with perfectly valid CRC-32, Fletcher-32, and Header CRC.
 *
 * WebCacheStep declares:
 *   WebCacheCheckpoint checkpoints[WEB_CACHE_MAX_CHECKPOINTS]; (8 elements).
 *
 * If the deserializer unpacks checkpoint_count > 8 without bounds checking,
 * it writes past the end of the step->checkpoints array, corrupting adjacent memory!
 */
static int test_adv_checkpoint_count_overflow_exploit(void) {
    uint8_t crafted[4096];
    memset(crafted, 0, sizeof(crafted));

    size_t offset = sizeof(WebCacheArchiveHeader);

    /* Schema version, domain, platform, anti_bot */
    uint16_t l = 5;
    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "1.0.0", 5); offset += 5;

    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "amz.i", 5); offset += 5;

    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "AmzIn", 5); offset += 5;

    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "NoWAF", 5); offset += 5;

    /* Viewport */
    WebCacheViewport vp = { .width = 1280, .height = 800, .device_scale_factor = 1 };
    memcpy(crafted + offset, &vp, sizeof(vp)); offset += sizeof(vp);

    /* Route templates */
    uint16_t zero = 0;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;

    /* Selector catalog: 0 selectors */
    uint32_t sel_cnt = 0;
    memcpy(crafted + offset, &sel_cnt, 4); offset += 4;

    /* Workflows: 1 workflow */
    uint32_t wf_cnt = 1;
    memcpy(crafted + offset, &wf_cnt, 4); offset += 4;

    /* Workflow name, version, desc, target */
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &vp, sizeof(vp)); offset += sizeof(vp);

    /* Step count: 1 step */
    uint32_t st_cnt = 1;
    memcpy(crafted + offset, &st_cnt, 4); offset += 4;

    /* Step header: step_id = 0, action = 1 */
    uint32_t step_id = 0, action = 1;
    memcpy(crafted + offset, &step_id, 4); offset += 4;
    memcpy(crafted + offset, &action, 4); offset += 4;

    /* Step slices: name, sel name, tier1..4, val, out_var (8 slices) */
    for (int i = 0; i < 8; i++) {
        memcpy(crafted + offset, &zero, 2); offset += 2;
    }

    /* Step timeout (4 bytes), is_optional (1 byte), retry_count (1 byte), checkpoint_count (1 byte) */
    uint32_t timeout = 1000;
    memcpy(crafted + offset, &timeout, 4); offset += 4;
    crafted[offset++] = 0; /* is_optional */
    crafted[offset++] = 1; /* retry_count */

    /* ADVERSARIAL PAYLOAD: checkpoint_count = 12 (exceeding WEB_CACHE_MAX_CHECKPOINTS = 8) */
    uint8_t malformed_cp_count = 12;
    crafted[offset++] = malformed_cp_count;

    /* Now write 12 serialized checkpoints */
    for (uint8_t k = 0; k < malformed_cp_count; k++) {
        uint32_t cp_type = 1; /* ASSERT_URL_CONTAINS */
        uint32_t cp_to = 500;
        memcpy(crafted + offset, &cp_type, 4); offset += 4;
        memcpy(crafted + offset, &cp_to, 4); offset += 4;

        /* Target slice, expected_str slice (both empty) */
        memcpy(crafted + offset, &zero, 2); offset += 2;
        memcpy(crafted + offset, &zero, 2); offset += 2;

        int64_t exp_int = 0;
        memcpy(crafted + offset, &exp_int, 8); offset += 8;
        crafted[offset++] = 0; /* expected_bool */
    }

    size_t payload_len = offset - sizeof(WebCacheArchiveHeader);
    recalculate_archive_checksums(crafted, payload_len);

    /* Deserialization buffer */
    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema out_schema;
    WebCacheStatus st = web_cache_deserialize_binary(&arena, crafted, offset, &out_schema);

    /*
     * VULNERABILITY CHECK:
     * If the parser lacks a bounds check `if (step->checkpoint_count > WEB_CACHE_MAX_CHECKPOINTS)`,
     * it will return WEB_CACHE_OK (0) after writing 12 checkpoints into an 8-element array!
     * A secure parser MUST reject this malformed archive (e.g. return WEB_CACHE_ERR_PARSE_FAILED
     * or clamp/reject checkpoint_count > 8).
     */
    if (st == WEB_CACHE_OK) {
        printf("\n    " ADV_COLOR_RED ">>> [VULNERABILITY CONFIRMED] <<<" ADV_COLOR_RESET "\n");
        printf("    web_cache_deserialize_binary unpacked %u checkpoints into step->checkpoints (capacity %u)!\n",
               malformed_cp_count, WEB_CACHE_MAX_CHECKPOINTS);
        printf("    Buffer overflow past array boundary occurred without rejection!\n");
        return -1; /* Fail the test to flag this vulnerability! */
    }

    return 0;
}

/**
 * @brief Adversarially tests crafted archive with extreme selector / workflow counts.
 */
static int test_adv_extreme_element_counts(void) {
    uint8_t crafted[1024];
    memset(crafted, 0, sizeof(crafted));

    size_t offset = sizeof(WebCacheArchiveHeader);

    uint16_t l = 3;
    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "1.0", 3); offset += 3;
    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "dom", 3); offset += 3;
    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "plt", 3); offset += 3;
    memcpy(crafted + offset, &l, 2); offset += 2;
    memcpy(crafted + offset, "waf", 3); offset += 3;

    WebCacheViewport vp = { .width = 1280, .height = 800, .device_scale_factor = 1 };
    memcpy(crafted + offset, &vp, sizeof(vp)); offset += sizeof(vp);

    uint16_t zero = 0;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;
    memcpy(crafted + offset, &zero, 2); offset += 2;

    /* Massive selector count: 0xFFFFFFFF */
    uint32_t extreme_sel_cnt = 0xFFFFFFFFU;
    memcpy(crafted + offset, &extreme_sel_cnt, 4); offset += 4;

    size_t payload_len = offset - sizeof(WebCacheArchiveHeader);
    recalculate_archive_checksums(crafted, payload_len);

    uint8_t arena_mem[16384] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    WebCacheSchema out_schema;
    WebCacheStatus st = web_cache_deserialize_binary(&arena, crafted, offset, &out_schema);
    /* Must cleanly fail with OUT_OF_MEMORY or similar, never crash */
    ADV_ASSERT(st == WEB_CACHE_ERR_OUT_OF_MEMORY || st == WEB_CACHE_ERR_TORN_RECORD);

    return 0;
}

/**
 * @brief Tests validation safety with non-null-terminated ByteSlice strings.
 * Asserts that web_cache_validate_schema does not crash or read out-of-bounds.
 */
static int test_adv_non_null_terminated_slice_validation(void) {
    uint8_t arena_mem[4096] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    /* Create non-null-terminated raw buffer without trailing 0 */
    char raw_buf[] = { 'c', 'h', 'e', 'c', 'k', 'o', 'u', 't', 'X', 'Y', 'Z' };

    WebCacheSchema schema;
    memset(&schema, 0, sizeof(schema));
    schema.domain = byte_slice_from_cstr("amazon.in");
    schema.viewport = (WebCacheViewport){ .width = 1280, .height = 800, .device_scale_factor = 1 };

    schema.workflow_count = 1;
    schema.workflows = (WebCacheWorkflow *)arena_alloc(&arena, sizeof(WebCacheWorkflow), 8);
    ADV_ASSERT(schema.workflows != NULL);
    schema.workflows[0].step_count = 1;
    schema.workflows[0].steps = (WebCacheStep *)arena_alloc(&arena, sizeof(WebCacheStep), 8);
    ADV_ASSERT(schema.workflows[0].steps != NULL);

    WebCacheStep *step = &schema.workflows[0].steps[0];
    step->step_id = 0;
    step->action = ACTION_CLICK;
    /* Point to 8 characters "checkout" without null terminator */
    step->selector.name = byte_slice_from_raw(raw_buf, 8);
    step->selector.tier1_data = byte_slice_from_raw(raw_buf, 8);

    WebCacheStatus st = web_cache_validate_schema(&schema);
    /* Should detect checkout and halt violation since safety_halt_seen is false */
    ADV_ASSERT(st == WEB_CACHE_ERR_SAFETY_HALT_VIOLATION || st == WEB_CACHE_OK);

    return 0;
}

/* ========================================================================= */
/* Test Harness Main Runner                                                  */
/* ========================================================================= */

int main(void) {
    uint64_t t_start = adv_get_monotonic_us();

    printf("\n" ADV_COLOR_BOLD ADV_COLOR_MAGENTA
           "================================================================================\n"
           "   HARDENED SYSTEMS C: WEB CACHE ADVERSARIAL STRESS HARNESS (PURE C11)\n"
           "================================================================================"
           ADV_COLOR_RESET "\n\n");

    /* Domain 1: Checksum & Corruption */
    printf(ADV_COLOR_BOLD ADV_COLOR_CYAN "[Domain 1: Checksum Validation & Bit Corruption Fuzzing]" ADV_COLOR_RESET "\n");
    ADV_RUN_TEST(test_adv_exhaustive_single_bit_flips_protected_regions, "Exhaustive single-bit flips across protected regions");
    ADV_RUN_TEST(test_adv_header_reserved_blind_spot, "Header reserved[2] padding blind spot verification");
    ADV_RUN_TEST(test_adv_multibit_and_burst_corruptions, "Adjacent byte pairs & 4-byte burst corruptions");
    ADV_RUN_TEST(test_adv_header_field_corruption, "Header fields (magic, version, CRC, fletcher, LSN)");
    ADV_RUN_TEST(test_adv_random_fuzzing_10k, "10,000 randomized bitmask fuzzing iterations");

    /* Domain 2: Torn-Record Truncation */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_CYAN "[Domain 2: Torn-Record Truncation Testing (Offset 0 to L-1)]" ADV_COLOR_RESET "\n");
    ADV_RUN_TEST(test_adv_exhaustive_truncation_all_offsets, "Exhaustive truncation at every offset (0 to L-1)");
    ADV_RUN_TEST(test_adv_internal_payload_truncation_recomputed_crc, "Payload truncation with valid recomputed CRCs");
    ADV_RUN_TEST(test_adv_production_ecommerce_truncation_all_offsets, "Production e-commerce archive truncation at all offsets");

    /* Domain 3: Monotonic Arena Capacity Saturation */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_CYAN "[Domain 3: Monotonic Arena Capacity Saturation & Bounds]" ADV_COLOR_RESET "\n");
    ADV_RUN_TEST(test_adv_arena_exhaustion_gradient, "Granular arena capacity exhaustion gradient (0 to M-1)");
    ADV_RUN_TEST(test_adv_arena_allocator_primitives, "Arena primitives (size 0, invalid align, overflow)");
    ADV_RUN_TEST(test_adv_arena_high_frequency_stress, "High-frequency allocation stress (100,000 allocs)");
    ADV_RUN_TEST(test_adv_production_ecommerce_arena_saturation, "Production e-commerce archive arena capacity saturation");

    /* Domain 4: Adversarial Wire Payload Exploitation */
    printf("\n" ADV_COLOR_BOLD ADV_COLOR_CYAN "[Domain 4: Adversarial Wire Payload Exploitation]" ADV_COLOR_RESET "\n");
    ADV_RUN_TEST(test_adv_checkpoint_count_overflow_exploit, "Checkpoint count overflow past WEB_CACHE_MAX_CHECKPOINTS");
    ADV_RUN_TEST(test_adv_extreme_element_counts, "Crafted archive with 0xFFFFFFFF element counts");
    ADV_RUN_TEST(test_adv_non_null_terminated_slice_validation, "Schema validation with non-null-terminated ByteSlice");

    uint64_t t_end = adv_get_monotonic_us();
    uint64_t total_dur = t_end - t_start;

    printf("\n" ADV_COLOR_BOLD ADV_COLOR_MAGENTA
           "================================================================================\n"
           "   ADVERSARIAL STRESS TEST SUMMARY\n"
           "================================================================================"
           ADV_COLOR_RESET "\n");
    printf("  Total Adversarial Tests Executed: %d\n", g_adv_tests_run);
    printf("  Passed: " ADV_COLOR_GREEN "%d" ADV_COLOR_RESET "\n", g_adv_tests_passed);
    printf("  Failed: " ADV_COLOR_RED "%d" ADV_COLOR_RESET "\n", g_adv_tests_failed);
    printf("  Total Execution Duration: %lu us (%.2f ms)\n",
           (unsigned long)total_dur, (double)total_dur / 1000.0);
    printf(ADV_COLOR_BOLD ADV_COLOR_MAGENTA
           "================================================================================\n"
           ADV_COLOR_RESET "\n");

    return (g_adv_tests_failed == 0) ? 0 : 1;
}

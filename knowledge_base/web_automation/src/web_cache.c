/**
 * @file web_cache.c
 * @brief Pure C11 Deterministic Web Interaction Caching & Workflow Execution Engine.
 * @version 1.0.0
 *
 * Implements monotonic Arena bump-allocator, length-prefixed ByteSlices,
 * 4-tier cascading selector fallback, 5-type state assertion checkpoints,
 * mustache parameter interpolation, power-safe atomic persistence with
 * sibling write-rename and directory fsync, IEEE 802.3 CRC-32 and Fletcher-32,
 * binary wire format (WCA1) serialization/deserialization, zero-heap JSON parsing,
 * golden boundary safety gate, and hardware dongle safety interlocks.
 *
 * Strict C11 compliance, SEI CERT C, zero heap allocations in hot paths.
 */

#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE

#include "web_cache.h"
#include "dongle_safety.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <libgen.h>
#include <errno.h>

/* ========================================================================= */
/* 1. Memory Arena Allocator Primitives                                      */
/* ========================================================================= */

void arena_init(Arena *arena, void *buffer, size_t capacity) {
    if (!arena) return;
    arena->buffer = (uint8_t *)buffer;
    arena->capacity = buffer ? capacity : 0;
    arena->offset = 0;
    arena->peak_allocated = 0;
}

void *arena_alloc(Arena *arena, size_t size, size_t alignment) {
    if (!arena || !arena->buffer || size == 0) return NULL;
    if (alignment == 0) alignment = sizeof(void *);

    /* Enforce power-of-two alignment and capacity bounds */
    if ((alignment & (alignment - 1)) != 0 || alignment > arena->capacity) return NULL;

    uintptr_t current_addr = (uintptr_t)(arena->buffer + arena->offset);
    uintptr_t aligned_addr = (current_addr + (alignment - 1)) & ~(alignment - 1);
    size_t padding = aligned_addr - current_addr;

    /* Integer overflow protection & capacity check (CERT C INT30-C, MEM35-C) */
    if (padding > arena->capacity - arena->offset) return NULL;
    if (size > arena->capacity - (arena->offset + padding)) return NULL;

    size_t new_offset = arena->offset + padding + size;
    arena->offset = new_offset;
    if (new_offset > arena->peak_allocated) {
        arena->peak_allocated = new_offset;
    }
    return (void *)aligned_addr;
}

void *arena_alloc_zero(Arena *arena, size_t size, size_t alignment) {
    void *ptr = arena_alloc(arena, size, alignment);
    if (ptr) {
        memset(ptr, 0, size);
    }
    return ptr;
}

void arena_reset(Arena *arena) {
    if (arena) {
        arena->offset = 0;
    }
}

ArenaTemp arena_temp_begin(Arena *arena) {
    ArenaTemp temp;
    temp.parent = arena;
    temp.saved_offset = arena ? arena->offset : 0;
    return temp;
}

void arena_temp_end(ArenaTemp temp) {
    if (temp.parent && temp.saved_offset <= temp.parent->capacity) {
        temp.parent->offset = temp.saved_offset;
    }
}

size_t arena_available(const Arena *arena) {
    if (!arena || arena->offset > arena->capacity) return 0;
    return arena->capacity - arena->offset;
}

size_t arena_used(const Arena *arena) {
    return arena ? arena->offset : 0;
}

/* ========================================================================= */
/* 2. ByteSlice Length-Prefixed Strings & Views                              */
/* ========================================================================= */

ByteSlice byte_slice_from_cstr(const char *str) {
    if (!str) return BYTE_SLICE_EMPTY;
    return (ByteSlice){ .data = (const uint8_t *)str, .length = strlen(str) };
}

ByteSlice byte_slice_from_raw(const void *data, size_t length) {
    if (!data && length > 0) return BYTE_SLICE_EMPTY;
    return (ByteSlice){ .data = (const uint8_t *)data, .length = length };
}

bool byte_slice_is_empty(ByteSlice slice) {
    return slice.data == NULL || slice.length == 0;
}

bool byte_slice_equals(ByteSlice a, ByteSlice b) {
    if (a.length != b.length) return false;
    if (a.length == 0) return true;
    if (a.data == b.data) return true;
    if (!a.data || !b.data) return false;
    return memcmp(a.data, b.data, a.length) == 0;
}

bool byte_slice_equals_constant_time(ByteSlice a, ByteSlice b) {
    if (a.length != b.length) return false;
    if (a.length == 0) return true;
    if (!a.data || !b.data) return false;
    uint8_t diff = 0;
    for (size_t i = 0; i < a.length; i++) {
        diff |= (uint8_t)(a.data[i] ^ b.data[i]);
    }
    return diff == 0;
}

int byte_slice_sub(ByteSlice src, size_t offset, size_t len, ByteSlice *out) {
    if (!out) return -1;
    if (offset > src.length || len > src.length - offset) {
        *out = BYTE_SLICE_EMPTY;
        return -3; /* SYS_ERR_OUT_OF_BOUNDS */
    }
    out->data = src.data + offset;
    out->length = len;
    return 0;
}

int byte_slice_to_cstr(ByteSlice src, char *dest, size_t dest_cap) {
    if (!dest || dest_cap == 0) return -1;
    if (dest_cap < src.length + 1) return -4; /* SYS_ERR_BUFFER_TOO_SMALL */
    if (src.length > 0 && src.data) {
        memcpy(dest, src.data, src.length);
    }
    dest[src.length] = '\0';
    return 0;
}

char *byte_slice_dup_cstr(Arena *arena, ByteSlice src) {
    if (!arena) return NULL;
    char *p = (char *)arena_alloc(arena, src.length + 1, 1);
    if (!p) return NULL;
    if (src.length > 0 && src.data) {
        memcpy(p, src.data, src.length);
    }
    p[src.length] = '\0';
    return p;
}

/* ========================================================================= */
/* 3. Checksums: IEEE 802.3 CRC-32 & Dual-Accumulator Fletcher-32            */
/* ========================================================================= */

uint32_t web_cache_crc32(const void *buf, size_t len) {
    if (!buf && len > 0) return 0U;
    const uint8_t *p = (const uint8_t *)buf;
    uint32_t crc = 0xFFFFFFFFU;
    for (size_t i = 0; i < len; i++) {
        crc ^= p[i];
        for (int j = 0; j < 8; j++) {
            crc = (crc >> 1) ^ (0xEDB88320U & (0U - (crc & 1U)));
        }
    }
    return ~crc;
}

uint32_t web_cache_fletcher32(const uint16_t *data, size_t words) {
    if (!data && words > 0) return 0U;
    uint32_t sum1 = 0xffffU, sum2 = 0xffffU;
    while (words) {
        size_t tlen = words > 359 ? 359 : words;
        words -= tlen;
        do {
            sum1 += *data++;
            sum2 += sum1;
        } while (--tlen);
        sum1 = (sum1 & 0xffffU) + (sum1 >> 16);
        sum2 = (sum2 & 0xffffU) + (sum2 >> 16);
    }
    sum1 = (sum1 & 0xffffU) + (sum1 >> 16);
    sum2 = (sum2 & 0xffffU) + (sum2 >> 16);
    return (sum2 << 16) | sum1;
}

/* ========================================================================= */
/* 4. Cascading Multi-Tier Selector Resolver                                 */
/* ========================================================================= */

WebCacheStatus web_cache_resolve_selector(const WebCacheSelector *selector,
                                          uint32_t simulated_available_tier,
                                          ByteSlice *out_resolved) {
    if (!selector || !out_resolved) return WEB_CACHE_ERR_NULL_POINTER;

    if (simulated_available_tier <= 1 && !byte_slice_is_empty(selector->tier1_data)) {
        *out_resolved = selector->tier1_data;
        return WEB_CACHE_OK;
    }
    if (simulated_available_tier <= 2 && !byte_slice_is_empty(selector->tier2_aria)) {
        *out_resolved = selector->tier2_aria;
        return WEB_CACHE_OK;
    }
    if (simulated_available_tier <= 3 && !byte_slice_is_empty(selector->tier3_css)) {
        *out_resolved = selector->tier3_css;
        return WEB_CACHE_OK;
    }
    if (simulated_available_tier <= 4 && !byte_slice_is_empty(selector->tier4_xpath)) {
        *out_resolved = selector->tier4_xpath;
        return WEB_CACHE_OK;
    }

    *out_resolved = BYTE_SLICE_EMPTY;
    return WEB_CACHE_ERR_SCHEMA_DRIFT; /* -6 */
}

const char *web_cache_resolve_selector_cstr(const WebCacheSelector *selector, uint32_t simulated_tier) {
    ByteSlice resolved;
    if (web_cache_resolve_selector(selector, simulated_tier, &resolved) != WEB_CACHE_OK) {
        return NULL;
    }
    return (const char *)resolved.data;
}

/* ========================================================================= */
/* 5. Checkpoint State Assertion Evaluator                                   */
/* ========================================================================= */

bool web_cache_evaluate_checkpoint(const WebCacheCheckpoint *checkpoint,
                                   const char *actual_str,
                                   int64_t actual_int,
                                   bool actual_bool) {
    if (!checkpoint) return false;

    switch (checkpoint->type) {
        case CHECKPOINT_ASSERT_URL_CONTAINS: {
            if (!actual_str || byte_slice_is_empty(checkpoint->expected_str)) return false;
            size_t needle_len = checkpoint->expected_str.length;
            size_t haystack_len = strlen(actual_str);
            if (haystack_len < needle_len) return false;
            return memmem(actual_str, haystack_len, checkpoint->expected_str.data, needle_len) != NULL;
        }
        case CHECKPOINT_ASSERT_ELEMENT_EXISTS:
            return actual_bool;
        case CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH:
            return actual_int >= checkpoint->expected_int;
        case CHECKPOINT_ASSERT_EQUALS:
            return actual_bool == checkpoint->expected_bool;
        case CHECKPOINT_ASSERT_NOT_NULL:
            return actual_str != NULL && strlen(actual_str) > 0;
        default:
            return false;
    }
}

/* ========================================================================= */
/* 6. Mustache Parameter Interpolator                                        */
/* ========================================================================= */

WebCacheStatus web_cache_interpolate(ByteSlice template_str,
                                     ByteSlice key,
                                     ByteSlice val,
                                     char *out_buf,
                                     size_t out_size) {
    if (!out_buf || out_size == 0) return WEB_CACHE_ERR_INVALID_ARGUMENT;
    if (byte_slice_is_empty(template_str) || byte_slice_is_empty(key)) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }

    /* Guard 1: Integer overflow check on key.length + 4 (CERT C INT30-C, INT32-C) */
    if (key.length > SIZE_MAX - 4U) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }
    size_t needle_len = key.length + 4U;
    const uint8_t *tpl = template_str.data;
    size_t tpl_len = template_str.length;

    size_t found_idx = SIZE_MAX;
    if (tpl_len >= needle_len) {
        for (size_t i = 0; i <= tpl_len - needle_len; i++) {
            if (tpl[i] == '{' && tpl[i+1] == '{' &&
                memcmp(tpl + i + 2, key.data, key.length) == 0 &&
                tpl[i + 2 + key.length] == '}' && tpl[i + 3 + key.length] == '}') {
                found_idx = i;
                break;
            }
        }
    }

    if (found_idx != SIZE_MAX) {
        size_t prefix_len = found_idx;
        size_t suffix_len = tpl_len - (found_idx + needle_len);
        size_t val_len = val.length;

        /* Guard 2: Integer overflow check on prefix_len + suffix_len + val_len + 1 */
        size_t surrounding_len = prefix_len + suffix_len;
        if (surrounding_len > SIZE_MAX - 1U) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }
        if (val_len > (SIZE_MAX - surrounding_len - 1U)) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }
        size_t total_needed = surrounding_len + val_len + 1U;

        if (total_needed > out_size) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }

        if (prefix_len > 0) {
            memcpy(out_buf, tpl, prefix_len);
        }
        if (val_len > 0 && val.data) {
            memcpy(out_buf + prefix_len, val.data, val_len);
        }
        if (suffix_len > 0) {
            memcpy(out_buf + prefix_len + val_len, tpl + found_idx + needle_len, suffix_len);
        }
        out_buf[prefix_len + val_len + suffix_len] = '\0';
        return WEB_CACHE_OK;
    } else {
        /* Guard 3: Comparison without addition avoids tpl_len + 1 overflow */
        if (tpl_len >= out_size) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }
        memcpy(out_buf, tpl, tpl_len);
        out_buf[tpl_len] = '\0';
        return WEB_CACHE_OK;
    }
}

int web_cache_interpolate_cstr(const char *template_str, const char *key, const char *val, char *out_buf, size_t out_size) {
    if (!template_str || !key || !val) return -1;
    return (int)web_cache_interpolate(byte_slice_from_cstr(template_str),
                                      byte_slice_from_cstr(key),
                                      byte_slice_from_cstr(val),
                                      out_buf, out_size);
}

/* ========================================================================= */
/* 7. Power-Safe Atomic Persistence Engine                                   */
/* ========================================================================= */

WebCacheStatus web_cache_persist_atomic(const char *target_path, const void *data, size_t len) {
    if (!target_path || !data || len == 0) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }

    /* Dongle safety hardware interlock */
    if (!dongle_is_safe_path(target_path)) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }

    char dir_buf[1024];
    size_t target_len = strlen(target_path);
    if (target_len >= sizeof(dir_buf) - 32) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }
    memcpy(dir_buf, target_path, target_len + 1);
    char *dir_name = dirname(dir_buf);

    char tmp_path[1024];
    int n = snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.XXXXXX", target_path);
    if (n < 0 || (size_t)n >= sizeof(tmp_path)) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }

    int fd = mkstemp(tmp_path);
    if (fd < 0) {
        return WEB_CACHE_ERR_IO_WRITE;
    }

    if (fchmod(fd, 0644) < 0) {
        close(fd);
        unlink(tmp_path);
        return WEB_CACHE_ERR_IO_WRITE;
    }

    size_t total_written = 0;
    const uint8_t *ptr = (const uint8_t *)data;
    while (total_written < len) {
        ssize_t written = write(fd, ptr + total_written, len - total_written);
        if (written < 0) {
            if (errno == EINTR) continue;
            close(fd);
            unlink(tmp_path);
            return WEB_CACHE_ERR_IO_WRITE;
        }
        total_written += (size_t)written;
    }

    if (fsync(fd) < 0) {
        close(fd);
        unlink(tmp_path);
        return WEB_CACHE_ERR_IO_FSYNC;
    }

    if (close(fd) < 0) {
        unlink(tmp_path);
        return WEB_CACHE_ERR_IO_WRITE;
    }

    if (rename(tmp_path, target_path) < 0) {
        unlink(tmp_path);
        return WEB_CACHE_ERR_IO_RENAME;
    }

    int dir_fd = open(dir_name, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir_fd >= 0) {
        (void)fsync(dir_fd);
        close(dir_fd);
    }

    return WEB_CACHE_OK;
}

/* ========================================================================= */
/* 8. Binary Wire Archive (WCA1) Serialization & Deserialization             */
/* ========================================================================= */

static bool serialize_slice(uint8_t *buf, size_t cap, size_t *offset, ByteSlice slice) {
    if (*offset + 2 + slice.length > cap) return false;
    uint16_t len16 = (uint16_t)slice.length;
    memcpy(buf + *offset, &len16, 2);
    *offset += 2;
    if (slice.length > 0 && slice.data) {
        memcpy(buf + *offset, slice.data, slice.length);
        *offset += slice.length;
    }
    return true;
}

static bool deserialize_slice(Arena *arena, const uint8_t *buf, size_t total_len, size_t *offset, ByteSlice *out) {
    if (*offset + 2 > total_len) return false;
    uint16_t len16 = 0;
    memcpy(&len16, buf + *offset, 2);
    *offset += 2;
    if (*offset + len16 > total_len) return false;

    if (len16 == 0) {
        out->data = (const uint8_t *)"";
        out->length = 0;
        return true;
    }

    uint8_t *mem = (uint8_t *)arena_alloc(arena, (size_t)len16 + 1, 1);
    if (!mem) return false;
    memcpy(mem, buf + *offset, len16);
    mem[len16] = '\0';
    *offset += len16;

    out->data = mem;
    out->length = len16;
    return true;
}

WebCacheStatus web_cache_serialize_binary(const WebCacheSchema *schema,
                                          uint8_t *out_buf,
                                          size_t out_capacity,
                                          size_t *out_bytes_written) {
    if (!schema || !out_buf || !out_bytes_written) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }
    if (out_capacity < sizeof(WebCacheArchiveHeader)) {
        return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    }

    static uint64_t monotonic_lsn = 1;
    size_t offset = sizeof(WebCacheArchiveHeader);

    /* 1. Schema metadata */
    if (!serialize_slice(out_buf, out_capacity, &offset, schema->schema_version) ||
        !serialize_slice(out_buf, out_capacity, &offset, schema->domain) ||
        !serialize_slice(out_buf, out_capacity, &offset, schema->platform_name) ||
        !serialize_slice(out_buf, out_capacity, &offset, schema->anti_bot_tier)) {
        return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    }

    /* 2. Viewport */
    if (offset + sizeof(WebCacheViewport) > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    memcpy(out_buf + offset, &schema->viewport, sizeof(WebCacheViewport));
    offset += sizeof(WebCacheViewport);

    /* 3. Route templates */
    if (!serialize_slice(out_buf, out_capacity, &offset, schema->search_url_template) ||
        !serialize_slice(out_buf, out_capacity, &offset, schema->canonical_pdp_template) ||
        !serialize_slice(out_buf, out_capacity, &offset, schema->cart_view_url)) {
        return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    }

    /* 4. Selector Catalog */
    uint32_t sel_count = (uint32_t)schema->selector_count;
    if (offset + 4 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    memcpy(out_buf + offset, &sel_count, 4);
    offset += 4;

    for (size_t i = 0; i < schema->selector_count; i++) {
        const WebCacheSelector *s = &schema->selector_catalog[i];
        if (!serialize_slice(out_buf, out_capacity, &offset, s->name) ||
            !serialize_slice(out_buf, out_capacity, &offset, s->tier1_data) ||
            !serialize_slice(out_buf, out_capacity, &offset, s->tier2_aria) ||
            !serialize_slice(out_buf, out_capacity, &offset, s->tier3_css) ||
            !serialize_slice(out_buf, out_capacity, &offset, s->tier4_xpath)) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }
    }

    /* 5. Workflows */
    uint32_t wf_count = (uint32_t)schema->workflow_count;
    if (offset + 4 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
    memcpy(out_buf + offset, &wf_count, 4);
    offset += 4;

    for (size_t i = 0; i < schema->workflow_count; i++) {
        const WebCacheWorkflow *wf = &schema->workflows[i];
        if (!serialize_slice(out_buf, out_capacity, &offset, wf->name) ||
            !serialize_slice(out_buf, out_capacity, &offset, wf->version) ||
            !serialize_slice(out_buf, out_capacity, &offset, wf->description) ||
            !serialize_slice(out_buf, out_capacity, &offset, wf->target_url)) {
            return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        }

        if (offset + sizeof(WebCacheViewport) > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        memcpy(out_buf + offset, &wf->viewport, sizeof(WebCacheViewport));
        offset += sizeof(WebCacheViewport);

        uint32_t step_count = (uint32_t)wf->step_count;
        if (offset + 4 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
        memcpy(out_buf + offset, &step_count, 4);
        offset += 4;

        for (size_t j = 0; j < wf->step_count; j++) {
            const WebCacheStep *step = &wf->steps[j];
            if (offset + 8 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
            memcpy(out_buf + offset, &step->step_id, 4);
            uint32_t act = (uint32_t)step->action;
            memcpy(out_buf + offset + 4, &act, 4);
            offset += 8;

            if (!serialize_slice(out_buf, out_capacity, &offset, step->name) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->selector.name) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->selector.tier1_data) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->selector.tier2_aria) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->selector.tier3_css) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->selector.tier4_xpath) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->value_payload) ||
                !serialize_slice(out_buf, out_capacity, &offset, step->output_variable)) {
                return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
            }

            if (offset + 7 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
            memcpy(out_buf + offset, &step->timeout_ms, 4);
            out_buf[offset + 4] = (uint8_t)(step->is_optional ? 1 : 0);
            out_buf[offset + 5] = step->retry_count;
            out_buf[offset + 6] = step->checkpoint_count;
            offset += 7;

            for (size_t k = 0; k < step->checkpoint_count; k++) {
                const WebCacheCheckpoint *cp = &step->checkpoints[k];
                if (offset + 8 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
                uint32_t cpt = (uint32_t)cp->type;
                memcpy(out_buf + offset, &cpt, 4);
                memcpy(out_buf + offset + 4, &cp->timeout_ms, 4);
                offset += 8;

                if (!serialize_slice(out_buf, out_capacity, &offset, cp->target) ||
                    !serialize_slice(out_buf, out_capacity, &offset, cp->expected_str)) {
                    return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
                }

                if (offset + 9 > out_capacity) return WEB_CACHE_ERR_BUFFER_TOO_SMALL;
                memcpy(out_buf + offset, &cp->expected_int, 8);
                out_buf[offset + 8] = (uint8_t)(cp->expected_bool ? 1 : 0);
                offset += 9;
            }
        }
    }

    size_t payload_len = offset - sizeof(WebCacheArchiveHeader);
    uint32_t payload_crc = web_cache_crc32(out_buf + sizeof(WebCacheArchiveHeader), payload_len);
    uint32_t payload_fletcher = web_cache_fletcher32(
        (const uint16_t *)(out_buf + sizeof(WebCacheArchiveHeader)), payload_len / 2);

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    uint64_t epoch_us = ((uint64_t)ts.tv_sec * 1000000ULL) + ((uint64_t)ts.tv_nsec / 1000ULL);

    WebCacheArchiveHeader *hdr = (WebCacheArchiveHeader *)out_buf;
    hdr->magic = WEB_CACHE_MAGIC;
    hdr->version = WEB_CACHE_WIRE_VERSION;
    hdr->flags = 0;
    hdr->timestamp_us = epoch_us;
    hdr->lsn = monotonic_lsn++;
    hdr->payload_len = (uint32_t)payload_len;
    hdr->payload_crc32 = payload_crc;
    hdr->fletcher32 = payload_fletcher;
    hdr->reserved[0] = 0;
    hdr->reserved[1] = 0;
    hdr->header_crc32 = web_cache_crc32(hdr, 36);

    *out_bytes_written = offset;
    return WEB_CACHE_OK;
}

WebCacheStatus web_cache_deserialize_binary(Arena *arena,
                                            const uint8_t *archive_data,
                                            size_t archive_len,
                                            WebCacheSchema *out_schema) {
    if (!arena || !archive_data || !out_schema) {
        return WEB_CACHE_ERR_INVALID_ARGUMENT;
    }

    /* 1. Header size barrier */
    if (archive_len < sizeof(WebCacheArchiveHeader)) {
        return WEB_CACHE_ERR_TORN_RECORD; /* -15 */
    }

    const WebCacheArchiveHeader *hdr = (const WebCacheArchiveHeader *)archive_data;

    /* 2. Magic & version check */
    if (hdr->magic != WEB_CACHE_MAGIC || hdr->version != WEB_CACHE_WIRE_VERSION) {
        return WEB_CACHE_ERR_CORRUPT_HEADER; /* -13 */
    }

    /* 3. Header self-validation CRC */
    uint32_t calc_hdr_crc = web_cache_crc32(archive_data, 36);
    if (calc_hdr_crc != hdr->header_crc32) {
        return WEB_CACHE_ERR_CHECKSUM_MISMATCH; /* -14 */
    }

    /* 3b. Header reserved padding zero-validation */
    if (hdr->reserved[0] != 0 || hdr->reserved[1] != 0) {
        return WEB_CACHE_ERR_CORRUPT_HEADER; /* -13 */
    }

    /* 4. Torn record / truncated payload barrier */
    if (archive_len < sizeof(WebCacheArchiveHeader) + (size_t)hdr->payload_len) {
        return WEB_CACHE_ERR_TORN_RECORD; /* -15 */
    }

    /* 5. Dual payload integrity check (CRC-32 & Fletcher-32) */
    const uint8_t *payload = archive_data + sizeof(WebCacheArchiveHeader);
    uint32_t calc_crc = web_cache_crc32(payload, hdr->payload_len);
    if (calc_crc != hdr->payload_crc32) {
        return WEB_CACHE_ERR_CHECKSUM_MISMATCH; /* -14 */
    }

    uint32_t calc_fletcher = web_cache_fletcher32((const uint16_t *)payload, hdr->payload_len / 2);
    if (calc_fletcher != hdr->fletcher32) {
        return WEB_CACHE_ERR_CHECKSUM_MISMATCH; /* -14 */
    }

    /* 6. Unpack into Monotonic Arena */
    size_t offset = sizeof(WebCacheArchiveHeader);
    memset(out_schema, 0, sizeof(WebCacheSchema));

    if (!deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->schema_version) ||
        !deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->domain) ||
        !deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->platform_name) ||
        !deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->anti_bot_tier)) {
        return WEB_CACHE_ERR_OUT_OF_MEMORY;
    }

    if (offset + sizeof(WebCacheViewport) > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
    memcpy(&out_schema->viewport, archive_data + offset, sizeof(WebCacheViewport));
    offset += sizeof(WebCacheViewport);

    if (!deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->search_url_template) ||
        !deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->canonical_pdp_template) ||
        !deserialize_slice(arena, archive_data, archive_len, &offset, &out_schema->cart_view_url)) {
        return WEB_CACHE_ERR_OUT_OF_MEMORY;
    }

    /* Selectors */
    if (offset + 4 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
    uint32_t sel_count = 0;
    memcpy(&sel_count, archive_data + offset, 4);
    offset += 4;
    out_schema->selector_count = sel_count;

    if (sel_count > 0) {
        out_schema->selector_catalog = (WebCacheSelector *)arena_alloc_zero(arena, sel_count * sizeof(WebCacheSelector), 8);
        if (!out_schema->selector_catalog) return WEB_CACHE_ERR_OUT_OF_MEMORY;

        for (uint32_t i = 0; i < sel_count; i++) {
            WebCacheSelector *s = &out_schema->selector_catalog[i];
            if (!deserialize_slice(arena, archive_data, archive_len, &offset, &s->name) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &s->tier1_data) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &s->tier2_aria) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &s->tier3_css) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &s->tier4_xpath)) {
                return WEB_CACHE_ERR_OUT_OF_MEMORY;
            }
        }
    }

    /* Workflows */
    if (offset + 4 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
    uint32_t wf_count = 0;
    memcpy(&wf_count, archive_data + offset, 4);
    offset += 4;
    out_schema->workflow_count = wf_count;

    if (wf_count > 0) {
        out_schema->workflows = (WebCacheWorkflow *)arena_alloc_zero(arena, wf_count * sizeof(WebCacheWorkflow), 8);
        if (!out_schema->workflows) return WEB_CACHE_ERR_OUT_OF_MEMORY;

        for (uint32_t i = 0; i < wf_count; i++) {
            WebCacheWorkflow *wf = &out_schema->workflows[i];
            if (!deserialize_slice(arena, archive_data, archive_len, &offset, &wf->name) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &wf->version) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &wf->description) ||
                !deserialize_slice(arena, archive_data, archive_len, &offset, &wf->target_url)) {
                return WEB_CACHE_ERR_OUT_OF_MEMORY;
            }

            if (offset + sizeof(WebCacheViewport) > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
            memcpy(&wf->viewport, archive_data + offset, sizeof(WebCacheViewport));
            offset += sizeof(WebCacheViewport);

            if (offset + 4 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
            uint32_t step_count = 0;
            memcpy(&step_count, archive_data + offset, 4);
            offset += 4;
            wf->step_count = step_count;
            wf->max_steps = step_count;

            if (step_count > 0) {
                wf->steps = (WebCacheStep *)arena_alloc_zero(arena, step_count * sizeof(WebCacheStep), 8);
                if (!wf->steps) return WEB_CACHE_ERR_OUT_OF_MEMORY;

                for (uint32_t j = 0; j < step_count; j++) {
                    WebCacheStep *step = &wf->steps[j];
                    if (offset + 8 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
                    memcpy(&step->step_id, archive_data + offset, 4);
                    uint32_t act = 0;
                    memcpy(&act, archive_data + offset + 4, 4);
                    step->action = (WebCacheActionType)act;
                    offset += 8;

                    if (!deserialize_slice(arena, archive_data, archive_len, &offset, &step->name) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->selector.name) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->selector.tier1_data) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->selector.tier2_aria) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->selector.tier3_css) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->selector.tier4_xpath) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->value_payload) ||
                        !deserialize_slice(arena, archive_data, archive_len, &offset, &step->output_variable)) {
                        return WEB_CACHE_ERR_OUT_OF_MEMORY;
                    }

                    if (offset + 7 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
                    memcpy(&step->timeout_ms, archive_data + offset, 4);
                    step->is_optional = (archive_data[offset + 4] != 0);
                    step->retry_count = archive_data[offset + 5];
                    step->checkpoint_count = archive_data[offset + 6];
                    if (step->checkpoint_count > WEB_CACHE_MAX_CHECKPOINTS) {
                        return WEB_CACHE_ERR_CORRUPT_HEADER;
                    }
                    offset += 7;

                    for (uint8_t k = 0; k < step->checkpoint_count; k++) {
                        WebCacheCheckpoint *cp = &step->checkpoints[k];
                        if (offset + 8 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
                        uint32_t cpt = 0;
                        memcpy(&cpt, archive_data + offset, 4);
                        cp->type = (WebCacheCheckpointType)cpt;
                        memcpy(&cp->timeout_ms, archive_data + offset + 4, 4);
                        offset += 8;

                        if (!deserialize_slice(arena, archive_data, archive_len, &offset, &cp->target) ||
                            !deserialize_slice(arena, archive_data, archive_len, &offset, &cp->expected_str)) {
                            return WEB_CACHE_ERR_OUT_OF_MEMORY;
                        }

                        if (offset + 9 > archive_len) return WEB_CACHE_ERR_TORN_RECORD;
                        memcpy(&cp->expected_int, archive_data + offset, 8);
                        cp->expected_bool = (archive_data[offset + 8] != 0);
                        offset += 9;
                    }
                }
            }
        }
    }

    return WEB_CACHE_OK;
}

/* ========================================================================= */
/* 9. Pure C11 Zero-Heap JSON Schema Parser                                   */
/* ========================================================================= */

static const char *json_skip_ws(const char *p) {
    while (*p && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) {
        p++;
    }
    return p;
}

static const char *json_find_key(const char *json_obj, const char *key) {
    if (!json_obj || !key) return NULL;
    size_t key_len = strlen(key);
    const char *p = json_obj;
    while (*p) {
        if (*p == '"') {
            size_t bs_count = 0;
            const char *back = p - 1;
            while (back >= json_obj && *back == '\\') {
                bs_count++;
                back--;
            }
            if ((bs_count % 2) == 0) {
                const char *candidate = p + 1;
                if (strncmp(candidate, key, key_len) == 0 && candidate[key_len] == '"') {
                    const char *after = json_skip_ws(candidate + key_len + 1);
                    if (*after == ':') {
                        return json_skip_ws(after + 1);
                    }
                }
            }
        }
        p++;
    }
    return NULL;
}

static bool json_parse_string(const char *val_ptr, ByteSlice *out, Arena *arena) {
    if (!val_ptr) return false;
    val_ptr = json_skip_ws(val_ptr);
    if (*val_ptr != '"') return false;
    val_ptr++;
    const char *start = val_ptr;
    while (*val_ptr && *val_ptr != '"') {
        if (*val_ptr == '\\' && *(val_ptr + 1)) {
            val_ptr += 2;
        } else {
            val_ptr++;
        }
    }
    if (*val_ptr != '"') return false;
    size_t raw_len = val_ptr - start;
    char *buf = (char *)arena_alloc(arena, raw_len + 1, 1);
    if (!buf) return false;

    size_t out_len = 0;
    for (size_t i = 0; i < raw_len; i++) {
        if (start[i] == '\\' && i + 1 < raw_len) {
            i++;
            if (start[i] == 'n') buf[out_len++] = '\n';
            else if (start[i] == 't') buf[out_len++] = '\t';
            else if (start[i] == 'r') buf[out_len++] = '\r';
            else if (start[i] == '"') buf[out_len++] = '"';
            else if (start[i] == '\\') buf[out_len++] = '\\';
            else buf[out_len++] = start[i];
        } else {
            buf[out_len++] = start[i];
        }
    }
    buf[out_len] = '\0';
    out->data = (const uint8_t *)buf;
    out->length = out_len;
    return true;
}

static bool json_parse_uint32(const char *val_ptr, uint32_t *out) {
    if (!val_ptr) return false;
    val_ptr = json_skip_ws(val_ptr);
    if (*val_ptr < '0' || *val_ptr > '9') return false;
    char *end = NULL;
    unsigned long v = strtoul(val_ptr, &end, 10);
    *out = (uint32_t)v;
    return true;
}

static bool json_parse_int64(const char *val_ptr, int64_t *out) {
    if (!val_ptr) return false;
    val_ptr = json_skip_ws(val_ptr);
    if (*val_ptr != '-' && (*val_ptr < '0' || *val_ptr > '9')) return false;
    char *end = NULL;
    long long v = strtoll(val_ptr, &end, 10);
    *out = (int64_t)v;
    return true;
}

static bool json_parse_bool(const char *val_ptr, bool *out) {
    if (!val_ptr) return false;
    val_ptr = json_skip_ws(val_ptr);
    if (strncmp(val_ptr, "true", 4) == 0) {
        *out = true;
        return true;
    }
    if (strncmp(val_ptr, "false", 5) == 0) {
        *out = false;
        return true;
    }
    return false;
}

static const char *json_find_array(const char *json_obj, const char *key) {
    const char *val = json_find_key(json_obj, key);
    if (!val) return NULL;
    val = json_skip_ws(val);
    if (*val != '[') return NULL;
    return val;
}

static const char *json_next_object(const char *cursor, const char **obj_start, size_t *obj_len) {
    cursor = json_skip_ws(cursor);
    if (*cursor == '[') cursor++;
    cursor = json_skip_ws(cursor);
    if (*cursor == ',') cursor++;
    cursor = json_skip_ws(cursor);
    if (*cursor == ']' || *cursor == '\0') return NULL;

    if (*cursor != '{') return NULL;
    *obj_start = cursor;
    int depth = 0;
    bool in_str = false;
    const char *p = cursor;
    while (*p) {
        if (*p == '"') {
            size_t bs_count = 0;
            const char *back = p - 1;
            while (back >= cursor && *back == '\\') {
                bs_count++;
                back--;
            }
            if ((bs_count % 2) == 0) {
                in_str = !in_str;
            }
        } else if (!in_str) {
            if (*p == '{') depth++;
            else if (*p == '}') {
                depth--;
                if (depth == 0) {
                    p++;
                    *obj_len = p - *obj_start;
                    return p;
                }
            }
        }
        p++;
    }
    return NULL;
}

static WebCacheActionType map_action_string(const char *str, size_t len) {
    if (len == 8 && strncmp(str, "navigate", 8) == 0) return ACTION_NAVIGATE;
    if (len == 5 && strncmp(str, "click", 5) == 0) return ACTION_CLICK;
    if (len == 4 && strncmp(str, "fill", 4) == 0) return ACTION_FILL;
    if (len == 8 && strncmp(str, "evaluate", 8) == 0) return ACTION_EVALUATE;
    if ((len == 22 && strncmp(str, "dismiss_optional_modal", 22) == 0) ||
        (len == 13 && strncmp(str, "dismiss_modal", 13) == 0)) {
        return ACTION_DISMISS_OPTIONAL_MODAL;
    }
    if ((len == 19 && strncmp(str, "halt_at_safety_gate", 19) == 0) ||
        (len == 9 && strncmp(str, "halt_gate", 9) == 0)) {
        return ACTION_HALT_AT_SAFETY_GATE;
    }
    if (len == 16 && strncmp(str, "resolve_variable", 16) == 0) return ACTION_RESOLVE_VARIABLE;
    return ACTION_UNKNOWN;
}

static WebCacheCheckpointType map_checkpoint_string(const char *str, size_t len) {
    if (len == 19 && strncmp(str, "assert_url_contains", 19) == 0) return CHECKPOINT_ASSERT_URL_CONTAINS;
    if (len == 21 && strncmp(str, "assert_element_exists", 21) == 0) return CHECKPOINT_ASSERT_ELEMENT_EXISTS;
    if (len == 23 && strncmp(str, "assert_array_min_length", 23) == 0) return CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH;
    if (len == 13 && strncmp(str, "assert_equals", 13) == 0) return CHECKPOINT_ASSERT_EQUALS;
    if (len == 15 && strncmp(str, "assert_not_null", 15) == 0) return CHECKPOINT_ASSERT_NOT_NULL;
    return CHECKPOINT_UNKNOWN;
}

WebCacheStatus web_cache_parse_json(Arena *arena, const char *json_str, WebCacheSchema *out_schema) {
    if (!arena || !json_str || !out_schema) {
        return WEB_CACHE_ERR_NULL_POINTER;
    }

    const char *p = json_skip_ws(json_str);
    if (*p != '{') {
        return WEB_CACHE_ERR_PARSE_FAILED; /* -5 */
    }

    memset(out_schema, 0, sizeof(WebCacheSchema));

    /* Top-level metadata */
    (void)json_parse_string(json_find_key(json_str, "schema_version"), &out_schema->schema_version, arena);
    (void)json_parse_string(json_find_key(json_str, "domain"), &out_schema->domain, arena);
    (void)json_parse_string(json_find_key(json_str, "platform_name"), &out_schema->platform_name, arena);
    (void)json_parse_string(json_find_key(json_str, "anti_bot_tier"), &out_schema->anti_bot_tier, arena);

    /* Viewport */
    const char *vp = json_find_key(json_str, "viewport");
    if (vp) {
        (void)json_parse_uint32(json_find_key(vp, "width"), &out_schema->viewport.width);
        (void)json_parse_uint32(json_find_key(vp, "height"), &out_schema->viewport.height);
        (void)json_parse_uint32(json_find_key(vp, "device_scale_factor"), &out_schema->viewport.device_scale_factor);
        (void)json_parse_bool(json_find_key(vp, "is_mobile"), &out_schema->viewport.is_mobile);
        (void)json_parse_bool(json_find_key(vp, "has_touch"), &out_schema->viewport.has_touch);
    }
    if (out_schema->viewport.width == 0) {
        (void)json_parse_uint32(json_find_key(json_str, "width"), &out_schema->viewport.width);
    }
    if (out_schema->viewport.height == 0) {
        (void)json_parse_uint32(json_find_key(json_str, "height"), &out_schema->viewport.height);
    }

    /* Routes */
    const char *routes = json_find_key(json_str, "routes");
    if (routes) {
        (void)json_parse_string(json_find_key(routes, "search_url_template"), &out_schema->search_url_template, arena);
        (void)json_parse_string(json_find_key(routes, "canonical_pdp_template"), &out_schema->canonical_pdp_template, arena);
        (void)json_parse_string(json_find_key(routes, "cart_view_url"), &out_schema->cart_view_url, arena);
    }
    if (byte_slice_is_empty(out_schema->search_url_template)) {
        (void)json_parse_string(json_find_key(json_str, "search_url_template"), &out_schema->search_url_template, arena);
    }
    if (byte_slice_is_empty(out_schema->canonical_pdp_template)) {
        (void)json_parse_string(json_find_key(json_str, "canonical_pdp_template"), &out_schema->canonical_pdp_template, arena);
    }
    if (byte_slice_is_empty(out_schema->cart_view_url)) {
        (void)json_parse_string(json_find_key(json_str, "cart_view_url"), &out_schema->cart_view_url, arena);
    }

    /* Selector Catalog */
    const char *sel_arr = json_find_array(json_str, "selector_catalog");
    if (sel_arr) {
        out_schema->selector_catalog = (WebCacheSelector *)arena_alloc_zero(arena, WEB_CACHE_MAX_SELECTORS * sizeof(WebCacheSelector), 8);
        if (!out_schema->selector_catalog) return WEB_CACHE_ERR_OUT_OF_MEMORY;

        const char *cursor = sel_arr;
        const char *obj_start = NULL;
        size_t obj_len = 0;
        size_t count = 0;

        while ((cursor = json_next_object(cursor, &obj_start, &obj_len)) != NULL && count < WEB_CACHE_MAX_SELECTORS) {
            char obj_buf[2048];
            if (obj_len >= sizeof(obj_buf)) obj_len = sizeof(obj_buf) - 1;
            memcpy(obj_buf, obj_start, obj_len);
            obj_buf[obj_len] = '\0';

            WebCacheSelector *s = &out_schema->selector_catalog[count];
            memset(s, 0, sizeof(*s));
            (void)json_parse_string(json_find_key(obj_buf, "name"), &s->name, arena);
            if (!json_parse_string(json_find_key(obj_buf, "tier1_id"), &s->tier1_data, arena)) {
                (void)json_parse_string(json_find_key(obj_buf, "tier1_data"), &s->tier1_data, arena);
            }
            (void)json_parse_string(json_find_key(obj_buf, "tier2_aria"), &s->tier2_aria, arena);
            (void)json_parse_string(json_find_key(obj_buf, "tier3_css"), &s->tier3_css, arena);
            (void)json_parse_string(json_find_key(obj_buf, "tier4_xpath"), &s->tier4_xpath, arena);
            count++;
        }
        out_schema->selector_count = count;
    }

    /* Workflows */
    const char *wf_arr = json_find_array(json_str, "workflows");
    if (wf_arr) {
        out_schema->workflows = (WebCacheWorkflow *)arena_alloc_zero(arena, WEB_CACHE_MAX_WORKFLOWS * sizeof(WebCacheWorkflow), 8);
        if (!out_schema->workflows) return WEB_CACHE_ERR_OUT_OF_MEMORY;

        const char *cursor = wf_arr;
        const char *obj_start = NULL;
        size_t obj_len = 0;
        size_t wf_count = 0;

        while ((cursor = json_next_object(cursor, &obj_start, &obj_len)) != NULL && wf_count < WEB_CACHE_MAX_WORKFLOWS) {
            char wf_buf[65536];
            if (obj_len >= sizeof(wf_buf)) obj_len = sizeof(wf_buf) - 1;
            memcpy(wf_buf, obj_start, obj_len);
            wf_buf[obj_len] = '\0';

            WebCacheWorkflow *wf = &out_schema->workflows[wf_count];
            memset(wf, 0, sizeof(*wf));
            if (!json_parse_string(json_find_key(wf_buf, "name"), &wf->name, arena)) {
                (void)json_parse_string(json_find_key(wf_buf, "id"), &wf->name, arena);
            }
            (void)json_parse_string(json_find_key(wf_buf, "version"), &wf->version, arena);
            (void)json_parse_string(json_find_key(wf_buf, "description"), &wf->description, arena);
            (void)json_parse_string(json_find_key(wf_buf, "target_url"), &wf->target_url, arena);
            wf->viewport = out_schema->viewport;

            /* Steps */
            const char *steps_arr = json_find_array(wf_buf, "steps");
            if (steps_arr) {
                wf->steps = (WebCacheStep *)arena_alloc_zero(arena, WEB_CACHE_MAX_STEPS * sizeof(WebCacheStep), 8);
                if (!wf->steps) return WEB_CACHE_ERR_OUT_OF_MEMORY;

                const char *step_cur = steps_arr;
                const char *step_start = NULL;
                size_t step_len = 0;
                size_t step_count = 0;

                while ((step_cur = json_next_object(step_cur, &step_start, &step_len)) != NULL && step_count < WEB_CACHE_MAX_STEPS) {
                    char step_buf[16384];
                    if (step_len >= sizeof(step_buf)) step_len = sizeof(step_buf) - 1;
                    memcpy(step_buf, step_start, step_len);
                    step_buf[step_len] = '\0';

                    WebCacheStep *step = &wf->steps[step_count];
                    memset(step, 0, sizeof(*step));
                    step->step_id = (uint32_t)step_count;
                    if (!json_parse_uint32(json_find_key(step_buf, "step_index"), &step->step_id)) {
                        (void)json_parse_uint32(json_find_key(step_buf, "step_id"), &step->step_id);
                    }

                    ByteSlice act_slice;
                    if (json_parse_string(json_find_key(step_buf, "action"), &act_slice, arena)) {
                        step->action = map_action_string((const char *)act_slice.data, act_slice.length);
                    } else {
                        step->action = ACTION_UNKNOWN;
                    }

                    (void)json_parse_string(json_find_key(step_buf, "name"), &step->name, arena);

                    /* Selector: lookup in catalog if symbolic name */
                    ByteSlice sel_name;
                    if (json_parse_string(json_find_key(step_buf, "selector"), &sel_name, arena)) {
                        step->selector.name = sel_name;
                        for (size_t s_idx = 0; s_idx < out_schema->selector_count; s_idx++) {
                            if (byte_slice_equals(out_schema->selector_catalog[s_idx].name, sel_name)) {
                                step->selector = out_schema->selector_catalog[s_idx];
                                break;
                            }
                        }
                    }

                    /* Value payload / URL / Expression */
                    if (!json_parse_string(json_find_key(step_buf, "value_payload"), &step->value_payload, arena)) {
                        if (!json_parse_string(json_find_key(step_buf, "url"), &step->value_payload, arena)) {
                            (void)json_parse_string(json_find_key(step_buf, "expression"), &step->value_payload, arena);
                        }
                    }

                    (void)json_parse_string(json_find_key(step_buf, "output_variable"), &step->output_variable, arena);
                    (void)json_parse_uint32(json_find_key(step_buf, "timeout_ms"), &step->timeout_ms);
                    (void)json_parse_bool(json_find_key(step_buf, "optional"), &step->is_optional);

                    /* Checkpoints */
                    const char *cp_arr = json_find_array(step_buf, "checkpoints");
                    if (cp_arr) {
                        const char *cp_cur = cp_arr;
                        const char *cp_start = NULL;
                        size_t cp_len = 0;
                        uint8_t cp_count = 0;

                        while ((cp_cur = json_next_object(cp_cur, &cp_start, &cp_len)) != NULL && cp_count < WEB_CACHE_MAX_CHECKPOINTS) {
                            char cp_buf[2048];
                            if (cp_len >= sizeof(cp_buf)) cp_len = sizeof(cp_buf) - 1;
                            memcpy(cp_buf, cp_start, cp_len);
                            cp_buf[cp_len] = '\0';

                            WebCacheCheckpoint *cp = &step->checkpoints[cp_count];
                            memset(cp, 0, sizeof(*cp));
                            ByteSlice type_slice;
                            if (json_parse_string(json_find_key(cp_buf, "type"), &type_slice, arena)) {
                                cp->type = map_checkpoint_string((const char *)type_slice.data, type_slice.length);
                            } else {
                                cp->type = CHECKPOINT_UNKNOWN;
                            }

                            (void)json_parse_uint32(json_find_key(cp_buf, "timeout_ms"), &cp->timeout_ms);
                            (void)json_parse_string(json_find_key(cp_buf, "target"), &cp->target, arena);
                            (void)json_parse_string(json_find_key(cp_buf, "expected_str"), &cp->expected_str, arena);
                            (void)json_parse_int64(json_find_key(cp_buf, "expected_int"), &cp->expected_int);
                            (void)json_parse_bool(json_find_key(cp_buf, "expected_bool"), &cp->expected_bool);

                            cp_count++;
                        }
                        step->checkpoint_count = cp_count;
                    }

                    step_count++;
                }
                wf->step_count = step_count;
                wf->max_steps = step_count;
            }

            wf_count++;
        }
        out_schema->workflow_count = wf_count;
    }

    return WEB_CACHE_OK;
}

/* ========================================================================= */
/* 10. Schema Semantic Validator & Safety Gate Enforcement                   */
/* ========================================================================= */

static bool slice_contains_ci(ByteSlice slice, const char *token) {
    if (!slice.data || slice.length == 0 || !token) {
        return false;
    }
    size_t token_len = strlen(token);
    if (token_len == 0 || slice.length < token_len) {
        return false;
    }

    size_t limit = slice.length - token_len;
    for (size_t i = 0; i <= limit; i++) {
        bool match = true;
        for (size_t k = 0; k < token_len; k++) {
            uint8_t c1 = slice.data[i + k];
            uint8_t c2 = (uint8_t)token[k];
            if (c1 >= 'A' && c1 <= 'Z') c1 = (uint8_t)(c1 + ('a' - 'A'));
            if (c2 >= 'A' && c2 <= 'Z') c2 = (uint8_t)(c2 + ('a' - 'A'));
            if (c1 != c2) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

static bool is_checkout_slice(ByteSlice slice) {
    static const char * const CHECKOUT_TOKENS[] = {
        "checkout",
        "proceedToRetailCheckout",
        "buy-now",
        "buy now",
        "buynow"
    };
    for (size_t i = 0; i < sizeof(CHECKOUT_TOKENS) / sizeof(CHECKOUT_TOKENS[0]); i++) {
        if (slice_contains_ci(slice, CHECKOUT_TOKENS[i])) {
            return true;
        }
    }
    return false;
}

WebCacheStatus web_cache_validate_schema(const WebCacheSchema *schema) {
    if (!schema) return WEB_CACHE_ERR_NULL_POINTER;
    if (byte_slice_is_empty(schema->domain)) return WEB_CACHE_ERR_INVALID_ARGUMENT;
    if (schema->viewport.width == 0 || schema->viewport.height == 0) {
        return WEB_CACHE_ERR_INVALID_VIEWPORT;
    }

    for (size_t i = 0; i < schema->workflow_count; i++) {
        const WebCacheWorkflow *wf = &schema->workflows[i];
        if (wf->step_count == 0) return WEB_CACHE_ERR_INVALID_ARGUMENT;

        bool safety_halt_seen = false;
        for (size_t j = 0; j < wf->step_count; j++) {
            const WebCacheStep *step = &wf->steps[j];
            if (step->action == ACTION_UNKNOWN) {
                return WEB_CACHE_ERR_UNSUPPORTED_ACTION;
            }

            if (step->action == ACTION_HALT_AT_SAFETY_GATE) {
                safety_halt_seen = true;
            }

            /* Golden boundary check: multi-tier case-insensitive checkout halt */
            if (step->action == ACTION_CLICK) {
                bool is_checkout = is_checkout_slice(step->name) ||
                                   is_checkout_slice(step->selector.name) ||
                                   is_checkout_slice(step->selector.tier1_data) ||
                                   is_checkout_slice(step->selector.tier2_aria) ||
                                   is_checkout_slice(step->selector.tier3_css) ||
                                   is_checkout_slice(step->selector.tier4_xpath);
                if (is_checkout && !safety_halt_seen) {
                    return WEB_CACHE_ERR_SAFETY_HALT_VIOLATION;
                }
            }
        }
    }

    return WEB_CACHE_OK;
}

/**
 * @file web_cache.h
 * @brief Pure C11 Deterministic Web Interaction Caching & Workflow Execution Engine.
 * @version 1.0.0
 *
 * Designed exclusively for Linux x86_64 host architecture (Intel Core i3-1125G4).
 * Adheres strictly to C11 (ISO/IEC 9899:2011), POSIX.1-2008, SEI CERT C
 * (MEM35-C, ARR30-C, STR31-C, INT30-C, FIO-C), and GEMINI.md workspace rules.
 *
 * Architectural Invariants:
 *  1. ZERO Dynamic Heap Allocation (no malloc/calloc/realloc/free in hot paths).
 *  2. Monotonic bump-pointer memory arena allocation via Arena & ArenaTemp.
 *  3. Bounded length-prefixed ByteSlice string views preventing buffer overflows.
 *  4. 24/7 battery-less crash-resilient persistence via atomic_write_rename() + fsync.
 *  5. Hard Golden Boundary halt before retail checkout or financial payment actions.
 */

#ifndef WEB_CACHE_H
#define WEB_CACHE_H

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdalign.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/* 1. Bounded Architectural Constants & Geometry                             */
/* ========================================================================= */

#define WEB_CACHE_MAX_SELECTORS          64U
#define WEB_CACHE_MAX_STEPS              64U
#define WEB_CACHE_MAX_CHECKPOINTS         8U
#define WEB_CACHE_MAX_WORKFLOWS           8U
#define WEB_CACHE_MAX_SPEC_ROWS          64U
#define WEB_CACHE_MAX_CART_ITEMS         16U
#define WEB_CACHE_MAX_TEMPLATE_PARAMS    16U

#define WEB_CACHE_STRING_LEN_SHORT       64U
#define WEB_CACHE_STRING_LEN_MED        128U
#define WEB_CACHE_STRING_LEN_LONG       512U
#define WEB_CACHE_STRING_LEN_URL       1024U

#define WEB_CACHE_MAGIC           0x31414357U /* "WCA1" in little-endian uint32 */
#define WEB_CACHE_WIRE_VERSION            1U
#define WEB_CACHE_DEFAULT_ALIGNMENT       8U
#define WEB_CACHE_AVX512_ALIGNMENT       64U

/* ========================================================================= */
/* 2. Status & Error Codes (WebCacheStatus)                                   */
/* ========================================================================= */

typedef enum {
    /* Success & Informational Codes (>= 0) */
    WEB_CACHE_OK                                =  0,
    WEB_CACHE_STATUS_HALTED_AT_SAFETY_GATE      =  1,
    WEB_CACHE_STATUS_MODAL_DISMISSED            =  2,
    WEB_CACHE_STATUS_MODAL_NOT_PRESENT          =  3,

    /* Argument & Memory Errors (-1 to -4) */
    WEB_CACHE_ERR_INVALID_ARGUMENT              = -1,
    WEB_CACHE_ERR_NULL_POINTER                  = -2,
    WEB_CACHE_ERR_OUT_OF_MEMORY                 = -3,
    WEB_CACHE_ERR_BUFFER_TOO_SMALL              = -4,

    /* Schema & Validation Errors (-5 to -8) */
    WEB_CACHE_ERR_PARSE_FAILED                  = -5,
    WEB_CACHE_ERR_SCHEMA_DRIFT                  = -6, /* All 4 selector tiers failed */
    WEB_CACHE_ERR_CHECKPOINT_FAILED             = -7, /* State assertion evaluated false */
    WEB_CACHE_ERR_UNSUPPORTED_ACTION            = -8, /* Unknown or illegal action code */

    /* Execution & Safety Gate Errors (-9 to -12) */
    WEB_CACHE_ERR_SAFETY_HALT_VIOLATION         = -9, /* Attempted checkout click past gate */
    WEB_CACHE_ERR_TIMEOUT                       = -10,
    WEB_CACHE_ERR_MAX_STEPS_EXCEEDED            = -11,
    WEB_CACHE_ERR_INVALID_VIEWPORT              = -12,

    /* Persistence & Wire Format Errors (-13 to -19) */
    WEB_CACHE_ERR_CORRUPT_HEADER                = -13,
    WEB_CACHE_ERR_CHECKSUM_MISMATCH             = -14,
    WEB_CACHE_ERR_TORN_RECORD                   = -15,
    WEB_CACHE_ERR_IO_WRITE                      = -16,
    WEB_CACHE_ERR_IO_FSYNC                      = -17,
    WEB_CACHE_ERR_IO_RENAME                     = -18,
    WEB_CACHE_ERR_INTERPOLATION_FAILED          = -19
} WebCacheStatus;

/* ========================================================================= */
/* 3. Core Memory Arena & Slice Primitives                                   */
/* ========================================================================= */

/**
 * @struct Arena
 * @brief Monotonic bump-pointer memory arena backed by caller-supplied buffer.
 */
typedef struct {
    uint8_t *buffer;          /**< Pointer to contiguous pre-allocated memory pool */
    size_t   capacity;        /**< Total memory capacity in bytes */
    size_t   offset;          /**< Current monotonic bump offset in bytes */
    size_t   peak_allocated;  /**< High-water mark for diagnostic profiling */
} Arena;

/**
 * @struct ArenaTemp
 * @brief Scoped scratchpad token used to rollback temporary allocations in O(1).
 */
typedef struct {
    Arena  *parent;           /**< Pointer to parent Arena */
    size_t  saved_offset;     /**< Checkpoint bump offset to restore on scope exit */
} ArenaTemp;

/**
 * @struct ByteSlice
 * @brief Length-prefixed non-owning view of contiguous immutable bytes.
 */
typedef struct {
    const uint8_t *data;      /**< Pointer to immutable byte array */
    size_t         length;    /**< Length in bytes */
} ByteSlice;

#define BYTE_SLICE_LITERAL(s) ((ByteSlice){ .data = (const uint8_t *)(s), .length = sizeof(s) - 1U })
#define BYTE_SLICE_EMPTY      ((ByteSlice){ .data = NULL, .length = 0U })

/* Arena Primitive Prototypes */
void      arena_init(Arena *arena, void *buffer, size_t capacity);
void     *arena_alloc(Arena *arena, size_t size, size_t alignment);
void     *arena_alloc_zero(Arena *arena, size_t size, size_t alignment);
void      arena_reset(Arena *arena);
ArenaTemp arena_temp_begin(Arena *arena);
void      arena_temp_end(ArenaTemp temp);
size_t    arena_available(const Arena *arena);
size_t    arena_used(const Arena *arena);

/* ByteSlice Primitive Prototypes */
ByteSlice byte_slice_from_cstr(const char *str);
ByteSlice byte_slice_from_raw(const void *data, size_t length);
bool      byte_slice_is_empty(ByteSlice slice);
bool      byte_slice_equals(ByteSlice a, ByteSlice b);
bool      byte_slice_equals_constant_time(ByteSlice a, ByteSlice b);
int       byte_slice_sub(ByteSlice src, size_t offset, size_t len, ByteSlice *out);
int       byte_slice_to_cstr(ByteSlice src, char *dest, size_t dest_cap);
char     *byte_slice_dup_cstr(Arena *arena, ByteSlice src);

/* ========================================================================= */
/* 4. Action & Checkpoint Enumerations                                       */
/* ========================================================================= */

/**
 * @enum WebCacheActionType
 * @brief Discrete browser automation actions executed by the C engine.
 */
typedef enum {
    ACTION_NAVIGATE                 = 1, /**< Navigate to URL or route template */
    ACTION_CLICK                    = 2, /**< Dispatch trusted kinematic click to element */
    ACTION_FILL                     = 3, /**< Focus and type text payload into input */
    ACTION_EVALUATE                 = 4, /**< Execute isolated-world JS expression & extract */
    ACTION_DISMISS_OPTIONAL_MODAL   = 5, /**< Non-fatal modal/interstitial dismissal */
    ACTION_HALT_AT_SAFETY_GATE      = 6, /**< Hard stop before retail checkout/payment */
    ACTION_RESOLVE_VARIABLE         = 7, /**< Bind runtime variable into workflow state */
    ACTION_UNKNOWN                  = 99 /**< Illegal / uninitialized sentinel */
} WebCacheActionType;

#define ACTION_DISMISS_MODAL ACTION_DISMISS_OPTIONAL_MODAL
#define ACTION_HALT_GATE     ACTION_HALT_AT_SAFETY_GATE

/**
 * @enum WebCacheCheckpointType
 * @brief Deterministic state assertion operators validating navigation integrity.
 */
typedef enum {
    CHECKPOINT_ASSERT_URL_CONTAINS     = 1, /**< Current URL contains target substring */
    CHECKPOINT_ASSERT_ELEMENT_EXISTS   = 2, /**< DOM element is attached and visible */
    CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH = 3, /**< Extracted result array length >= expected */
    CHECKPOINT_ASSERT_EQUALS           = 4, /**< Extracted boolean or value matches expected */
    CHECKPOINT_ASSERT_NOT_NULL         = 5, /**< Extracted property exists and non-empty */
    CHECKPOINT_UNKNOWN                 = 99 /**< Illegal / uninitialized sentinel */
} WebCacheCheckpointType;

#ifndef ASSERT_URL_CONTAINS
#define ASSERT_URL_CONTAINS     CHECKPOINT_ASSERT_URL_CONTAINS
#endif
#ifndef ASSERT_ELEMENT_EXISTS
#define ASSERT_ELEMENT_EXISTS   CHECKPOINT_ASSERT_ELEMENT_EXISTS
#endif
#ifndef ASSERT_ARRAY_MIN_LENGTH
#define ASSERT_ARRAY_MIN_LENGTH CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH
#endif
#ifndef ASSERT_EQUALS
#define ASSERT_EQUALS           CHECKPOINT_ASSERT_EQUALS
#endif
#ifndef ASSERT_NOT_NULL
#define ASSERT_NOT_NULL         CHECKPOINT_ASSERT_NOT_NULL
#endif

/* ========================================================================= */
/* 5. Cascading Multi-Tier Selector Hierarchy                                */
/* ========================================================================= */

/**
 * @struct WebCacheSelector
 * @brief 4-tier cascading selector resolution hierarchy.
 *
 * Resolution follows a strict deterministic fallback priority:
 *   Tier 1: High-specificity stable data attributes or primary IDs (`[data-asin]`, `#id`).
 *   Tier 2: W3C ARIA accessibility roles and labels (`[aria-label='...']`, `[role='button']`).
 *   Tier 3: Contextually scoped hierarchical CSS paths (`form.nav-searchbar input[type='text']`).
 *   Tier 4: Structural XPath expressions (`//input[@id='...']`).
 *
 * When all 4 tiers fail to resolve, the engine returns WEB_CACHE_ERR_SCHEMA_DRIFT (-6).
 */
typedef struct {
    ByteSlice name;         /**< Symbolic selector identifier (e.g., "search_box") */
    ByteSlice tier1_data;   /**< Tier 1: Primary ID or high-specificity data attribute */
    ByteSlice tier2_aria;   /**< Tier 2: ARIA accessibility role or label selector */
    ByteSlice tier3_css;    /**< Tier 3: Scoped hierarchical CSS selector */
    ByteSlice tier4_xpath;  /**< Tier 4: XPath fallback selector */
} WebCacheSelector;

#define tier1_id tier1_data

/* ========================================================================= */
/* 6. Step & Checkpoint Execution Structures                                 */
/* ========================================================================= */

/**
 * @struct WebCacheCheckpoint
 * @brief Pre-condition or post-condition state assertion attached to a step.
 * Exactly 64 bytes (1 AVX-512 cache line).
 */
typedef struct {
    WebCacheCheckpointType type;          /**< Assertion operator */
    uint32_t               timeout_ms;    /**< Timeout in milliseconds before assertion fails */
    ByteSlice              target;        /**< Element selector name or variable expression */
    ByteSlice              expected_str;  /**< Expected string substring (if applicable) */
    int64_t                expected_int;  /**< Expected integer threshold or length */
    bool                   expected_bool; /**< Expected boolean flag */
    uint8_t                reserved[15];  /**< Alignment padding to 64 bytes */
} WebCacheCheckpoint;

/**
 * @struct WebCacheStep
 * @brief Discrete execution unit within an automated workflow.
 * Exactly 656 bytes (656 % 8 == 0, 656 % 16 == 0).
 */
typedef struct {
    uint32_t           step_id;         /**< Sequential 0-based step index */
    WebCacheActionType action;          /**< Action primitive to execute */
    ByteSlice          name;            /**< Descriptive step name */
    WebCacheSelector   selector;        /**< 4-tier cascading selector structure (80 bytes) */
    ByteSlice          value_payload;   /**< Input value, JS expression, or URL template */
    ByteSlice          output_variable; /**< Variable name to store extracted result */
    uint32_t           timeout_ms;      /**< Maximum allowed execution duration in ms */
    bool               is_optional;     /**< If true, failure does not abort workflow */
    uint8_t            retry_count;     /**< Maximum retry attempts before error */
    uint8_t            checkpoint_count;/**< Count of active checkpoints (<= 8) */
    uint8_t            reserved_pad;    /**< Padding byte to 8-byte boundary */
    WebCacheCheckpoint checkpoints[WEB_CACHE_MAX_CHECKPOINTS]; /**< Array of state assertions (512 bytes) */
} WebCacheStep;

/* ========================================================================= */
/* 7. Viewport & Workflow Specification Structures                           */
/* ========================================================================= */

/**
 * @struct WebCacheViewport
 * @brief Target browser display geometry and touch emulation parameters.
 */
typedef struct {
    uint32_t width;              /**< Screen width in physical pixels (e.g., 1920 or 1280) */
    uint32_t height;             /**< Screen height in physical pixels (e.g., 1080 or 800) */
    uint32_t device_scale_factor;/**< DPR (typically 1 for desktop, 2 for retina) */
    bool     is_mobile;          /**< Emulate mobile user agent / viewport */
    bool     has_touch;          /**< Emulate touch screen capabilities */
    uint8_t  reserved[2];        /**< Padding to 4-byte multiple */
} WebCacheViewport;

/**
 * @struct WebCacheWorkflow
 * @brief Complete deterministic automated workflow procedure.
 */
typedef struct {
    ByteSlice        name;              /**< Unique workflow identifier (e.g., "amazon_search_cart") */
    ByteSlice        version;           /**< Workflow semantic version (e.g., "1.0.0") */
    ByteSlice        description;       /**< Human-readable workflow description */
    ByteSlice        target_url;        /**< Initial navigation entrypoint URL */
    WebCacheViewport viewport;          /**< Required browser viewport geometry */
    size_t           step_count;        /**< Number of steps in active workflow */
    size_t           max_steps;         /**< Capacity of allocated steps array */
    WebCacheStep    *steps;             /**< Pointer to contiguous steps array allocated in Arena */
} WebCacheWorkflow;

/**
 * @struct WebCacheSchema
 * @brief Top-level interaction caching schema encompassing routes and selector catalogs.
 */
typedef struct {
    ByteSlice          schema_version;         /**< Format version (e.g., "1.0.0") */
    ByteSlice          domain;                 /**< Primary target domain (e.g., "amazon.in") */
    ByteSlice          platform_name;          /**< Target platform (e.g., "Amazon India") */
    ByteSlice          anti_bot_tier;          /**< Anti-bot classification (e.g., "Standard_WAF") */
    WebCacheViewport   viewport;               /**< Default viewport configuration */
    ByteSlice          search_url_template;    /**< Search route template (`https://.../s?k={{query}}`) */
    ByteSlice          canonical_pdp_template; /**< PDP route template (`https://.../dp/{{asin}}`) */
    ByteSlice          cart_view_url;          /**< Cart view route (`https://.../cart/view.html`) */
    size_t             selector_count;         /**< Total registered selectors in catalog */
    WebCacheSelector  *selector_catalog;       /**< Array of catalog selectors in Arena */
    size_t             workflow_count;         /**< Total registered workflows */
    WebCacheWorkflow  *workflows;              /**< Array of workflows in Arena */
} WebCacheSchema;

/* ========================================================================= */
/* 8. Binary Wire Serialization & Persistence Header                         */
/* ========================================================================= */

#pragma pack(push, 1)
/**
 * @struct WebCacheArchiveHeader
 * @brief 48-byte packed header preceding serialized binary workflow archives.
 *
 * Wire Format Layout:
 *   [00..03] Magic: 0x31414357 ("WCA1" little-endian uint32)
 *   [04..05] Format Version: 1
 *   [06..07] Flags / Reserved
 *   [08..15] Microsecond Epoch Timestamp
 *   [16..23] Strictly Monotonic Log Sequence Number (LSN)
 *   [24..27] Payload Byte Length
 *   [28..31] Payload CRC-32 (IEEE 802.3)
 *   [32..35] Payload Fletcher-32 Checksum
 *   [36..39] Header CRC-32 (computed over bytes 00..35)
 *   [40..47] Reserved 64-bit alignment padding
 */
typedef struct {
    uint32_t magic;            /**< WEB_CACHE_MAGIC (0x31414357) */
    uint16_t version;          /**< WEB_CACHE_WIRE_VERSION (1) */
    uint16_t flags;            /**< Operational serialization flags */
    uint64_t timestamp_us;     /**< Unix microsecond epoch timestamp */
    uint64_t lsn;              /**< Monotonic Log Sequence Number */
    uint32_t payload_len;      /**< Length of payload body in bytes */
    uint32_t payload_crc32;    /**< CRC-32 of payload body */
    uint32_t fletcher32;       /**< Fletcher-32 checksum of payload body */
    uint32_t header_crc32;     /**< CRC-32 of first 36 bytes of header */
    uint32_t reserved[2];      /**< Padding to 48 bytes (48 % 8 == 0) */
} WebCacheArchiveHeader;
#pragma pack(pop)

/* Compile-time static structural assertions */
_Static_assert(sizeof(ByteSlice) == 16, "ByteSlice must be exactly 16 bytes");
_Static_assert(sizeof(WebCacheSelector) == 80, "WebCacheSelector must be exactly 80 bytes");
_Static_assert(sizeof(WebCacheCheckpoint) == 64, "WebCacheCheckpoint must be exactly 64 bytes");
_Static_assert(sizeof(WebCacheStep) == 656, "WebCacheStep must be exactly 656 bytes");
_Static_assert(sizeof(WebCacheArchiveHeader) == 48, "WebCacheArchiveHeader must be exactly 48 bytes");
_Static_assert(offsetof(WebCacheArchiveHeader, header_crc32) == 36, "header_crc32 must reside at offset 36");

/* ========================================================================= */
/* 9. Core Function Prototypes & Interface Contract                          */
/* ========================================================================= */

/**
 * @brief Parse a UTF-8 JSON schema string into a strongly-typed WebCacheSchema.
 *
 * Allocates all string slices, selector entries, and workflow arrays out of the
 * provided monotonic Arena. Guarantees zero dynamic heap allocation.
 *
 * @param arena Backing bump-pointer arena for AST allocations.
 * @param json_str Null-terminated UTF-8 JSON text.
 * @param out_schema Pointer to destination schema structure.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_parse_json(Arena *arena, const char *json_str, WebCacheSchema *out_schema);

/**
 * @brief Validate internal structural invariants of a parsed WebCacheSchema.
 *
 * Checks domain presence, viewport > 0, selector counts, and asserts that
 * all workflow steps reference legal action codes.
 *
 * @param schema Pointer to WebCacheSchema to validate.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_validate_schema(const WebCacheSchema *schema);

/**
 * @brief Resolve a cascading 4-tier selector down to an active query string.
 *
 * Evaluates tiers sequentially (Tier 1 -> Tier 2 -> Tier 3 -> Tier 4).
 * If a tier is missing or unavailable, falls back to the next tier.
 * If all 4 tiers are exhausted, returns WEB_CACHE_ERR_SCHEMA_DRIFT (-6).
 *
 * @param selector Pointer to 4-tier selector structure.
 * @param simulated_available_tier Highest tier available (1..4). Pass 1 for normal resolution.
 * @param out_resolved Pointer to ByteSlice receiving the resolved selector string.
 * @return WEB_CACHE_OK (0) on success, or WEB_CACHE_ERR_SCHEMA_DRIFT (-6).
 */
WebCacheStatus web_cache_resolve_selector(const WebCacheSelector *selector,
                                          uint32_t simulated_available_tier,
                                          ByteSlice *out_resolved);

/**
 * @brief Evaluate a checkpoint state assertion against runtime values.
 *
 * @param checkpoint Assertion specification.
 * @param actual_str Actual string extracted from page / URL (may be NULL).
 * @param actual_int Actual integer extracted or array length.
 * @param actual_bool Actual boolean status.
 * @return true if assertion passes, false if assertion fails.
 */
bool web_cache_evaluate_checkpoint(const WebCacheCheckpoint *checkpoint,
                                   const char *actual_str,
                                   int64_t actual_int,
                                   bool actual_bool);

/**
 * @brief Interpolate template parameters into a URL or script expression.
 *
 * Replaces `{{key}}` in template_str with val. Enforces strict bounds checking.
 *
 * @param template_str Source template string with `{{key}}` tokens.
 * @param key Variable name to replace (without braces).
 * @param val Replacement string value.
 * @param out_buf Destination character buffer.
 * @param out_size Total capacity of out_buf in bytes.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_interpolate(ByteSlice template_str,
                                     ByteSlice key,
                                     ByteSlice val,
                                     char *out_buf,
                                     size_t out_size);

/**
 * @brief Power-safe atomic file persistence with NVMe media and directory sync.
 *
 * Implements the atomic write-rename pattern engineered for 24/7 battery-less
 * host operation on Linux x86_64:
 *   1. Creates sibling temporary file in the destination directory (`mkstemp`).
 *   2. Writes full payload loop with EINTR retry protection.
 *   3. Calls fsync(fd) to flush NVMe hardware write caches.
 *   4. Closes fd.
 *   5. Calls rename(temp, target) replacing directory inode atomically.
 *   6. Opens parent directory (`O_RDONLY | O_DIRECTORY`).
 *   7. Calls fsync(dir_fd) to commit directory entry to storage media.
 *   8. Closes dir_fd.
 *
 * @param target_path Destination file path.
 * @param data Memory buffer to persist.
 * @param len Byte size of buffer.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_persist_atomic(const char *target_path, const void *data, size_t len);

/**
 * @brief Serialize WebCacheSchema into packed binary wire archive (`WCA1`).
 *
 * Computes payload length, CRC-32, Fletcher-32, and writes 48-byte header.
 *
 * @param schema Source schema to serialize.
 * @param out_buf Output memory buffer.
 * @param out_capacity Capacity of out_buf in bytes.
 * @param out_bytes_written Pointer to receive total bytes written.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_serialize_binary(const WebCacheSchema *schema,
                                          uint8_t *out_buf,
                                          size_t out_capacity,
                                          size_t *out_bytes_written);

/**
 * @brief Single-pass zero-copy deserializer reconstructing schema in Arena.
 *
 * Verifies archive magic, header CRC-32, and payload CRC-32/Fletcher-32.
 * Reconstructs pointer graphs in the provided Arena.
 *
 * @param arena Backing memory arena for deserialized structures.
 * @param archive_data Raw binary archive buffer.
 * @param archive_len Byte length of archive_data.
 * @param out_schema Pointer to receive reconstructed WebCacheSchema.
 * @return WEB_CACHE_OK (0) on success, or negative WebCacheStatus code.
 */
WebCacheStatus web_cache_deserialize_binary(Arena *arena,
                                            const uint8_t *archive_data,
                                            size_t archive_len,
                                            WebCacheSchema *out_schema);

/**
 * @brief Compute standard IEEE 802.3 32-bit Cyclic Redundancy Check (CRC-32).
 */
uint32_t web_cache_crc32(const void *buf, size_t len);

/**
 * @brief Compute dual 16-bit accumulator Fletcher-32 checksum.
 */
uint32_t web_cache_fletcher32(const uint16_t *data, size_t words);

/* Compatibility / Convenience Helpers */
const char *web_cache_resolve_selector_cstr(const WebCacheSelector *selector, uint32_t simulated_tier);
int         web_cache_interpolate_cstr(const char *template_str, const char *key, const char *val, char *out_buf, size_t out_size);

#ifdef __cplusplus
}
#endif

#endif /* WEB_CACHE_H */

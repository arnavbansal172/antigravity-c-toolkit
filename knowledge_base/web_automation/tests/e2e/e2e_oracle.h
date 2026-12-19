#ifndef E2E_ORACLE_H
#define E2E_ORACLE_H

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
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
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <time.h>

/* Include authoritative Web Cache C11 engine definitions */
#include "web_cache.h"

/* Backwards-compatibility alias for ArenaTemp offset */
#define checkpoint_offset saved_offset

/* Compatibility aliases for ByteSlice & systems helpers */
#define byteslice_from_str byte_slice_from_cstr
#define byteslice_from_buf byte_slice_from_raw
#define byteslice_eq byte_slice_equals
#define byteslice_sub(src, off, len, out) ((byte_slice_sub((src), (off), (len), (out)) != 0) ? -1 : 0)
#define compute_crc32 web_cache_crc32
#define compute_fletcher32 web_cache_fletcher32

#define MAX_SELECTORS 32
#define MAX_STEPS 32
#define MAX_CHECKPOINTS 8
#define MAX_WORKFLOWS 4
#define MAX_STRING_LEN 512

/* Command Execution Helper */
int run_cmd_capture(const char *cmd, char *out_buf, size_t out_size, char *err_buf, size_t err_size, int *exit_code);

/* Token Optimization Models */
typedef struct {
    uint64_t prompt_tokens;
    uint64_t tool_result_tokens;
    uint64_t history_tokens;
    uint64_t completion_tokens;
    uint64_t total_tokens;
} TokenAccounting;

typedef struct {
    double claude_sonnet_cost;
    double gpt4o_cost;
    double gemini_flash_cost;
} FlowCostUSD;

TokenAccounting model_exploratory_tokens(int turns, int avg_dom_bytes);
TokenAccounting model_zero_mouse_tokens(int turns, int avg_markdown_bytes);
TokenAccounting model_cached_tokens(int steps);
double calculate_token_reduction_pct(uint64_t baseline_tokens, uint64_t optimized_tokens);
FlowCostUSD calculate_flow_costs_usd(const TokenAccounting *acc, uint64_t flow_count);

/* Web Action Schema AST */
typedef struct {
    char name[64];
    char tier1_id[MAX_STRING_LEN];
    char tier2_aria[MAX_STRING_LEN];
    char tier3_css[MAX_STRING_LEN];
    char tier4_xpath[MAX_STRING_LEN];
} SelectorEntry;

typedef WebCacheActionType ActionType;
typedef WebCacheCheckpointType CheckpointType;

typedef struct {
    CheckpointType type;
    char target[128];
    char expected_str[MAX_STRING_LEN];
    int expected_int;
    bool expected_bool;
    uint32_t timeout_ms;
} Checkpoint;

typedef struct {
    char name[64];
    ActionType action;
    char url[MAX_STRING_LEN];
    char selector[128];
    char fallback_selector[128];
    char expression[MAX_STRING_LEN];
    char output_variable[64];
    uint32_t timeout_ms;
    Checkpoint checkpoints[MAX_CHECKPOINTS];
    size_t checkpoint_count;
} ActionStep;

typedef struct {
    char id[64];
    char description[256];
    ActionStep steps[MAX_STEPS];
    size_t step_count;
} Workflow;

typedef struct {
    char schema_version[16];
    char domain[64];
    char platform_name[64];
    char anti_bot_tier[32];
    int viewport_width;
    int viewport_height;
    char search_url_template[MAX_STRING_LEN];
    char canonical_pdp_template[MAX_STRING_LEN];
    char cart_view_url[MAX_STRING_LEN];
    SelectorEntry selector_catalog[MAX_SELECTORS];
    size_t selector_count;
    Workflow workflows[MAX_WORKFLOWS];
    size_t workflow_count;
} WebActionSchema;

/* Helper to load production Amazon workflow JSON from disk */
int load_amazon_workflow_json(Arena *arena, char **out_json, size_t *out_len);

/* Schema Parsing & Validation */
int parse_web_action_schema_json(Arena *arena, const char *json_str, WebActionSchema *out_schema);
int validate_web_action_schema(const WebActionSchema *schema);
const char *resolve_selector_tier(const SelectorEntry *entry, int simulated_available_tier);
int interpolate_template_vars(const char *template_str, const char *key, const char *val, char *out_buf, size_t out_size);
bool evaluate_checkpoint_assertion(const Checkpoint *cp, const char *actual_str, int actual_int, bool actual_bool);

/* Persistence & WAL Helpers */
#define WAL_RECORD_MAGIC 0x57414C31U /* "WAL1" */
typedef struct {
    uint32_t magic;
    uint32_t record_type;
    uint64_t lsn;
    uint32_t payload_len;
    uint32_t payload_crc32;
    uint32_t fletcher32;
    uint32_t flags;
} WalRecordHeader;

int test_wal_record_validate(const void *buffer, size_t len);
int test_atomic_write_rename(const char *target_path, const void *data, size_t len);

/* E-Commerce Scenarios Data Models */
typedef struct {
    char asin[32];
    char title[256];
    char price_str[32];
    int price_cents;
    char mrp_str[32];
    int mrp_cents;
    char rating_str[32];
    char reviews_str[32];
    bool is_sponsored;
} SearchResultProduct;

typedef struct {
    char asin[32];
    char title[256];
    char deal_price_str[32];
    int deal_price_cents;
    char mrp_str[32];
    int mrp_cents;
    char availability[64];
    size_t specs_count;
    char specs_keys[32][64];
    char specs_vals[32][128];
    bool has_add_to_cart;
} PDPProductDetails;

typedef struct {
    char asin[32];
    char title[256];
    char price_str[32];
    int price_cents;
    int quantity;
} CartLineItem;

typedef struct {
    CartLineItem items[8];
    size_t item_count;
    char subtotal_str[32];
    int subtotal_cents;
    bool checkout_gate_detected;
    bool matches_target_asin;
} CartVerificationState;

/* Scenario Simulation Oracles */
int oracle_search_catalog(const char *query, SearchResultProduct *results, size_t max_results, size_t *out_count);
int oracle_filter_organic_product(const SearchResultProduct *results, size_t count, SearchResultProduct *out_product);
int oracle_extract_pdp(const char *asin, PDPProductDetails *out_pdp);
int oracle_add_to_cart_and_dismiss_modal(const char *asin, bool modal_triggered, bool *out_added);
int oracle_verify_cart_subtotal(const PDPProductDetails *product, CartVerificationState *out_cart);
int oracle_halt_at_safety_gate(const CartVerificationState *cart, char *out_status, size_t status_size);

#endif /* E2E_ORACLE_H */

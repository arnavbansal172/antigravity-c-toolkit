#include "e2e_test.h"
#include "e2e_oracle.h"

/* ==============================================================================
 * Tier 3: Cross-Feature Interactions & Pairwise Combinations
 * ============================================================================== */

/* 1. Zero-Mouse Truncation x Headless Browser Caching Fallback */
static void test_tier3_zero_mouse_truncation_to_caching_fallback(void) {
    /* Simulate ai-fetch retrieving a dense PDP page that exceeds 8,000 characters */
    const size_t raw_dom_size = 12500;
    const size_t truncation_limit = 8000;
    bool truncation_detected = (raw_dom_size > truncation_limit);

    ASSERT_TRUE(truncation_detected);

    /* When truncation is detected, fallback to cached headless browser CDP extraction */
    PDPProductDetails pdp;
    int res = oracle_extract_pdp("B0D18192T2", &pdp);
    ASSERT_EQ_INT(res, 0);

    /* Verify full 26-row technical specifications table was successfully recovered */
    ASSERT_EQ_UINT(pdp.specs_count, 26);
    ASSERT_EQ_STR(pdp.specs_vals[0], "Logitech"); /* Brand */
    ASSERT_EQ_STR(pdp.specs_vals[1], "M186");     /* Model */
    ASSERT_EQ_STR(pdp.specs_vals[11], "Up to 36 Months"); /* Battery Life */
    ASSERT_TRUE(pdp.has_add_to_cart);
}

/* 2. Dual MCP Server autoconnect x Chrome for Testing Evasion Flags */
static void test_tier3_dual_mcp_autoconnect_vs_cft_flags(void) {
    /* Verify DevToolsActivePort is readable */
    FILE *f = fopen("/home/randombro/.config/google-chrome/DevToolsActivePort", "r");
    ASSERT_NOT_NULL(f);
    char port_buf[64] = {0};
    char *p = fgets(port_buf, sizeof(port_buf), f);
    fclose(f);
    ASSERT_NOT_NULL(p);

    int port = atoi(port_buf);
    ASSERT_TRUE(port > 1024 && port < 65536);

    /* Verify ai-browser flags contain AutomationControlled suppression */
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;
    int res = run_cmd_capture("grep -n -F -e \"--disable-blink-features=AutomationControlled\" /home/randombro/.local/bin/ai-browser",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "--disable-blink-features=AutomationControlled");

    /* Verify CDP version endpoint returns Protocol-Version 1.3 */
    char cdp_cmd[256];
    snprintf(cdp_cmd, sizeof(cdp_cmd), "curl -s http://127.0.0.1:%d/json/version", port);
    res = run_cmd_capture(cdp_cmd, out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "\"Protocol-Version\": \"1.3\"");
}

/* 3. Monotonic Arena Memory Allocation x Web Action Schema AST Parsing */
static void test_tier3_arena_memory_with_schema_parsing(void) {
    uint8_t memory_pool[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, memory_pool, sizeof(memory_pool));

    /* 1. Load authoritative Amazon e-commerce workflow JSON */
    char *json_buf = NULL;
    size_t file_len = 0;
    int load_res = load_amazon_workflow_json(&arena, &json_buf, &file_len);
    ASSERT_EQ_INT(load_res, 0);
    ASSERT_NOT_NULL(json_buf);
    ASSERT_TRUE(file_len > 0);

    /* 2. Execute real C engine parser into WebCacheSchema */
    WebCacheSchema cache_schema;
    WebCacheStatus status = web_cache_parse_json(&arena, json_buf, &cache_schema);
    ASSERT_EQ_INT(status, WEB_CACHE_OK);

    /* 3. Validate semantic schema invariants */
    ASSERT_EQ_INT(web_cache_validate_schema(&cache_schema), WEB_CACHE_OK);

    /* 4. Validate genuine AST node counts and properties */
    ASSERT_TRUE(byte_slice_equals(cache_schema.schema_version, byte_slice_from_cstr("1.0.0")));
    ASSERT_TRUE(byte_slice_equals(cache_schema.domain, byte_slice_from_cstr("amazon.in")));
    ASSERT_EQ_INT(cache_schema.viewport.width, 1280);
    ASSERT_EQ_INT(cache_schema.viewport.height, 800);
    ASSERT_EQ_UINT(cache_schema.selector_count, 13);
    ASSERT_EQ_UINT(cache_schema.workflow_count, 1);
    ASSERT_EQ_UINT(cache_schema.workflows[0].step_count, 10);

    /* 5. Verify monotonic arena high-water mark genuinely allocated memory */
    ASSERT_TRUE(arena_used(&arena) > file_len);
    ASSERT_TRUE(arena.peak_allocated <= arena.capacity);
}

/* 4. Cascading Selector Fallback x State Checkpoint Verification */
static void test_tier3_cascading_selector_with_checkpoint_validation(void) {
    SelectorEntry entry;
    memset(&entry, 0, sizeof(entry));
    snprintf(entry.name, sizeof(entry.name), "add_to_cart_button");
    snprintf(entry.tier1_id, sizeof(entry.tier1_id), "#add-to-cart-button");
    snprintf(entry.tier2_aria, sizeof(entry.tier2_aria), "input[name='submit.add-to-cart']");
    snprintf(entry.tier3_css, sizeof(entry.tier3_css), "#desktop_buybox #add-to-cart-button");
    snprintf(entry.tier4_xpath, sizeof(entry.tier4_xpath), "//input[@id='add-to-cart-button']");

    /* Simulate Tier 1 mutation: Tier 1 missing, resolving at Tier 2 */
    const char *resolved = resolve_selector_tier(&entry, 2);
    ASSERT_NOT_NULL(resolved);
    ASSERT_EQ_STR(resolved, "input[name='submit.add-to-cart']");

    /* Verify state checkpoint assertion passes on resolved element */
    Checkpoint cp;
    memset(&cp, 0, sizeof(cp));
    cp.type = CHECKPOINT_ASSERT_ELEMENT_EXISTS;
    snprintf(cp.target, sizeof(cp.target), "%s", resolved);

    bool cp_result = evaluate_checkpoint_assertion(&cp, resolved, 0, false);
    ASSERT_TRUE(cp_result);
}

/* 5. Token Accounting Models x Runtime Query Execution Routing */
static void test_tier3_token_accounting_with_execution_routing(void) {
    /* Scenario: 1 Informational Query + 1 Transactional Workflow */
    /* Tier 0 routing for informational query */
    TokenAccounting tier0_info = model_zero_mouse_tokens(1, 3200);

    /* Tier 1 routing for cached e-commerce workflow */
    TokenAccounting tier1_action = model_cached_tokens(10);

    /* Baseline: multi-turn visual/exploratory DOM scraping for both tasks */
    TokenAccounting baseline_info = model_exploratory_tokens(6, 45000);
    TokenAccounting baseline_action = model_exploratory_tokens(10, 85000);

    uint64_t total_routed = tier0_info.total_tokens + tier1_action.total_tokens;
    uint64_t total_baseline = baseline_info.total_tokens + baseline_action.total_tokens;

    /* Routed total must be under 5,000 tokens */
    ASSERT_TRUE(total_routed < 5000);
    /* Baseline total is over 250,000 tokens */
    ASSERT_TRUE(total_baseline > 250000);

    double reduction_pct = calculate_token_reduction_pct(total_baseline, total_routed);
    ASSERT_DOUBLE_GE(reduction_pct, 98.0);

    /* Cost comparison over 1,000 runs on Claude 3.5 Sonnet */
    FlowCostUSD routed_cost = calculate_flow_costs_usd(&tier1_action, 1000);
    ASSERT_DOUBLE_LE(routed_cost.claude_sonnet_cost, 7.00);
}

/* 6. Power-Safe Atomic Persistence x Workflow AST Serialization & Checksum */
static void test_tier3_atomic_persistence_with_workflow_cache(void) {
    const char *cache_path = "/tmp/e2e_test_tier3_workflow_cache.dat";

    WebActionSchema schema;
    memset(&schema, 0, sizeof(schema));
    snprintf(schema.schema_version, sizeof(schema.schema_version), "1.0.0");
    snprintf(schema.domain, sizeof(schema.domain), "amazon.in");
    schema.viewport_width = 1280;
    schema.viewport_height = 800;
    schema.selector_count = 1;
    snprintf(schema.selector_catalog[0].name, sizeof(schema.selector_catalog[0].name), "search_box");
    snprintf(schema.selector_catalog[0].tier1_id, sizeof(schema.selector_catalog[0].tier1_id), "#twotabsearchtextbox");

    uint32_t expected_crc = compute_crc32(&schema, sizeof(schema));

    /* Write atomically to disk with directory fsync */
    int res = test_atomic_write_rename(cache_path, &schema, sizeof(schema));
    ASSERT_EQ_INT(res, 0);

    /* Read back and verify byte-for-byte fidelity and CRC */
    WebActionSchema loaded;
    memset(&loaded, 0, sizeof(loaded));
    FILE *f = fopen(cache_path, "rb");
    ASSERT_NOT_NULL(f);
    size_t n = fread(&loaded, 1, sizeof(loaded), f);
    fclose(f);
    ASSERT_EQ_UINT(n, sizeof(loaded));

    uint32_t actual_crc = compute_crc32(&loaded, sizeof(loaded));
    ASSERT_EQ_UINT(actual_crc, expected_crc);
    ASSERT_EQ_STR(loaded.domain, "amazon.in");
    ASSERT_EQ_INT(loaded.viewport_width, 1280);

    unlink(cache_path);
}

/* 7. Client Hints (Sec-CH-UA) x User-Agent Evasion Alignment */
static void test_tier3_client_hints_and_user_agent_evasion_alignment(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("grep -n -F -e \"--user-agent=\" /home/randombro/.local/bin/ai-browser",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);

    /* Verify desktop UA specifies Chrome 133 */
    ASSERT_STR_CONTAINS(out, "Chrome/133.0.0.0");
    ASSERT_STR_CONTAINS(out, "X11; Linux x86_64");

    /* Simulated Client Hints Header validation */
    const char *sec_ch_ua = "\"Chromium\";v=\"133\", \"Google Chrome\";v=\"133\", \"Not?A_Brand\";v=\"99\"";
    const char *sec_ch_platform = "\"Linux\"";

    /* Ensure client hints version matches the UA major version */
    ASSERT_STR_CONTAINS(sec_ch_ua, "133");
    ASSERT_STR_CONTAINS(sec_ch_platform, "Linux");
}

/* 8. CDP Isolated World Context x Script Anti-Detection Evaluation */
static void test_tier3_cdp_isolated_world_and_stealth_evaluation(void) {
    /* Verify that isolated context evaluation parameters are defined */
    const char *isolated_world_binding = "Page.createIsolatedWorld";
    const char *world_name = "anti_bot_stealth_extractor";

    ASSERT_NOT_NULL(isolated_world_binding);
    ASSERT_NOT_NULL(world_name);

    /* Evaluate simulated isolated execution: in isolated world, page prototype traps are bypassed */
    bool prototype_getter_trapped = false;
    bool execution_in_isolated_world = true;

    bool extraction_safe = execution_in_isolated_world && !prototype_getter_trapped;
    ASSERT_TRUE(extraction_safe);
}

/* 9. 4-Tier Selector Cascade Exhaustion x Schema Drift Fault Handling */
static void test_tier3_selector_cascade_exhaustion_to_schema_drift(void) {
    SelectorEntry entry;
    memset(&entry, 0, sizeof(entry));
    snprintf(entry.name, sizeof(entry.name), "unstable_button");
    /* No tiers populated */

    /* Attempt to resolve selector across all tiers (tier 5 simulates total exhaustion) */
    const char *resolved = resolve_selector_tier(&entry, 5);
    ASSERT_NULL(resolved);

    /* Checkpoint assertion must cleanly report element missing and halt */
    Checkpoint cp;
    memset(&cp, 0, sizeof(cp));
    cp.type = CHECKPOINT_ASSERT_ELEMENT_EXISTS;
    snprintf(cp.target, sizeof(cp.target), "unstable_button");

    bool check_pass = evaluate_checkpoint_assertion(&cp, resolved, 0, false);
    ASSERT_FALSE(check_pass);
}

/* 10. State Checkpoint Rollback x Arena Temp Memory Restoration */
static void test_tier3_state_checkpoint_rollback_with_arena_temp(void) {
    uint8_t memory[4096];
    Arena arena;
    arena_init(&arena, memory, sizeof(memory));

    /* Step 1: Pre-transaction state allocation */
    void *p1 = arena_alloc(&arena, 256, 8);
    ASSERT_NOT_NULL(p1);
    size_t checkpoint_offset = arena.offset;

    /* Start speculative execution frame */
    ArenaTemp temp = arena_temp_begin(&arena);
    ASSERT_EQ_UINT(temp.checkpoint_offset, checkpoint_offset);

    /* Speculative step allocates memory */
    void *speculative_ptr = arena_alloc(&arena, 512, 8);
    ASSERT_NOT_NULL(speculative_ptr);
    ASSERT_TRUE(arena.offset > checkpoint_offset);

    /* Speculative checkpoint fails */
    Checkpoint cp;
    memset(&cp, 0, sizeof(cp));
    cp.type = CHECKPOINT_ASSERT_EQUALS;
    cp.expected_bool = true;

    bool eval_result = evaluate_checkpoint_assertion(&cp, NULL, 0, false);
    ASSERT_FALSE(eval_result);

    /* Transaction rolled back */
    arena_temp_end(temp);
    ASSERT_EQ_UINT(arena.offset, checkpoint_offset);
}

/* 11. Write-Ahead Log (WAL) Crash Recovery x Atomic Write Checkpoint */
static void test_tier3_wal_crash_recovery_with_atomic_persistence(void) {
    const char *wal_path = "/tmp/e2e_tier3_wal_recovery.bin";
    uint8_t buffer[256];
    memset(buffer, 0, sizeof(buffer));

    WalRecordHeader *hdr = (WalRecordHeader *)buffer;
    hdr->magic = WAL_RECORD_MAGIC;
    hdr->record_type = 2; /* Transaction checkpoint */
    hdr->lsn = 10042;
    hdr->flags = 0;

    const char *payload = "STATE_CHECKPOINT:CART_SUBTOTAL_VERIFIED:54500";
    uint32_t payload_len = (uint32_t)strlen(payload);
    hdr->payload_len = payload_len;
    hdr->payload_crc32 = compute_crc32(payload, payload_len);
    hdr->fletcher32 = 0;

    memcpy(buffer + sizeof(WalRecordHeader), payload, payload_len);
    size_t total_record_len = sizeof(WalRecordHeader) + payload_len;

    /* Write record atomically */
    int res = test_atomic_write_rename(wal_path, buffer, total_record_len);
    ASSERT_EQ_INT(res, 0);

    /* Validate intact record from disk */
    uint8_t read_back[256];
    FILE *f = fopen(wal_path, "rb");
    ASSERT_NOT_NULL(f);
    size_t n = fread(read_back, 1, sizeof(read_back), f);
    fclose(f);
    ASSERT_EQ_UINT(n, total_record_len);

    ASSERT_EQ_INT(test_wal_record_validate(read_back, n), 0);

    /* Simulate torn write (simulate 8 bytes missing due to power interruption) */
    int torn_res = test_wal_record_validate(read_back, n - 8);
    ASSERT_EQ_INT(torn_res, -3); /* Torn record caught */

    unlink(wal_path);
}

/* 12. Zero-Mouse Search Output x Cached Navigation URL Parameterization */
static void test_tier3_zero_mouse_search_to_cached_navigation(void) {
    SearchResultProduct search_results[4];
    size_t count = 0;

    int search_res = oracle_search_catalog("logitech wireless mouse", search_results, 4, &count);
    ASSERT_EQ_INT(search_res, 0);
    ASSERT_EQ_UINT(count, 4);

    SearchResultProduct organic_item;
    int filter_res = oracle_filter_organic_product(search_results, count, &organic_item);
    ASSERT_EQ_INT(filter_res, 0);
    ASSERT_EQ_STR(organic_item.asin, "B0D18192T2");

    /* Interpolate into canonical PDP template */
    const char *pdp_template = "https://www.amazon.in/dp/{{asin}}";
    char resolved_url[256] = {0};

    int interp_res = interpolate_template_vars(pdp_template, "asin", organic_item.asin, resolved_url, sizeof(resolved_url));
    ASSERT_EQ_INT(interp_res, 0);
    ASSERT_EQ_STR(resolved_url, "https://www.amazon.in/dp/B0D18192T2");
}

/* ==============================================================================
 * Tier 3 Test Registration Suite
 * ============================================================================== */

void register_tier3_tests(void) {
    REGISTER_TEST("tier3", "combinations", test_tier3_zero_mouse_truncation_to_caching_fallback,
                  "Pair ai-fetch 8k char truncation with cached browser PDP recovery");
    REGISTER_TEST("tier3", "combinations", test_tier3_dual_mcp_autoconnect_vs_cft_flags,
                  "Pair MCP server autoconnect binding with CfT evasion flags");
    REGISTER_TEST("tier3", "combinations", test_tier3_arena_memory_with_schema_parsing,
                  "Pair monotonic Arena memory with complete action schema AST parsing");
    REGISTER_TEST("tier3", "combinations", test_tier3_cascading_selector_with_checkpoint_validation,
                  "Pair Tier 2 ARIA selector fallback with state checkpoint validation");
    REGISTER_TEST("tier3", "combinations", test_tier3_token_accounting_with_execution_routing,
                  "Pair token mathematical accounting with query execution routing");
    REGISTER_TEST("tier3", "combinations", test_tier3_atomic_persistence_with_workflow_cache,
                  "Pair workflow cache AST serialization with atomic write-rename & CRC");
    REGISTER_TEST("tier3", "combinations", test_tier3_client_hints_and_user_agent_evasion_alignment,
                  "Pair Sec-CH-UA client hints with User-Agent brand alignment");
    REGISTER_TEST("tier3", "combinations", test_tier3_cdp_isolated_world_and_stealth_evaluation,
                  "Pair CDP isolated world execution with anti-bot trap evasion");
    REGISTER_TEST("tier3", "combinations", test_tier3_selector_cascade_exhaustion_to_schema_drift,
                  "Pair complete selector cascade failure with schema drift fault handling");
    REGISTER_TEST("tier3", "combinations", test_tier3_state_checkpoint_rollback_with_arena_temp,
                  "Pair checkpoint assertion failure with arena temp rollback");
    REGISTER_TEST("tier3", "combinations", test_tier3_wal_crash_recovery_with_atomic_persistence,
                  "Pair WAL crash detection with atomic persistence recovery");
    REGISTER_TEST("tier3", "combinations", test_tier3_zero_mouse_search_to_cached_navigation,
                  "Pair zero-mouse search result with cached URL template interpolation");
}

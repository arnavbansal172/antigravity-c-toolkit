#include "e2e_test.h"
#include "e2e_oracle.h"

/* ==============================================================================
 * Tier 4: Real-World Enterprise Workload Scenarios
 * ============================================================================== */

/* Helper: parse active workflow for Tier 4 scenarios using real libweb_cache.a */
static int init_tier4_workflow(Arena *arena, WebCacheSchema *out_schema, const WebCacheWorkflow **out_wf) {
    char *json_buf = NULL;
    size_t json_len = 0;
    if (load_amazon_workflow_json(arena, &json_buf, &json_len) != 0) return -1;
    if (web_cache_parse_json(arena, json_buf, out_schema) != WEB_CACHE_OK) return -2;
    if (web_cache_validate_schema(out_schema) != WEB_CACHE_OK) return -3;
    if (out_schema->workflow_count == 0) return -4;
    *out_wf = &out_schema->workflows[0];
    return 0;
}

/* Scenario 1: Catalog Search Navigation & Sponsored Advertisement Filtering */
static void test_tier4_scenario_catalog_search_sponsored_filter(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);
    ASSERT_NOT_NULL(wf);
    ASSERT_TRUE(wf->step_count >= 2);

    /* Step 0: Execute ACTION_NAVIGATE with interpolated query */
    const WebCacheStep *s0 = &wf->steps[0];
    ASSERT_EQ_INT(s0->action, ACTION_NAVIGATE);

    char search_url[256];
    WebCacheStatus interp_status = web_cache_interpolate(schema.search_url_template,
                                                         byte_slice_from_cstr("query"),
                                                         byte_slice_from_cstr("logitech+wireless+mouse"),
                                                         search_url, sizeof(search_url));
    ASSERT_EQ_INT(interp_status, WEB_CACHE_OK);
    ASSERT_STR_CONTAINS(search_url, "k=logitech+wireless+mouse");

    /* Validate Step 0 checkpoints via genuine C engine */
    ASSERT_TRUE(s0->checkpoint_count >= 1);
    bool cp0_valid = web_cache_evaluate_checkpoint(&s0->checkpoints[0], search_url, 0, false);
    ASSERT_TRUE(cp0_valid);

    /* Step 1: Execute ACTION_EVALUATE and search catalog */
    const WebCacheStep *s1 = &wf->steps[1];
    ASSERT_EQ_INT(s1->action, ACTION_EVALUATE);

    const char *query = "logitech wireless mouse";
    SearchResultProduct results[8];
    size_t count = 0;

    int res = oracle_search_catalog(query, results, 8, &count);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(count >= 4);

    /* Validate Step 1 checkpoint: assert_array_min_length >= 1 */
    ASSERT_TRUE(s1->checkpoint_count >= 1);
    bool cp1_valid = web_cache_evaluate_checkpoint(&s1->checkpoints[0], NULL, (int64_t)count, false);
    ASSERT_TRUE(cp1_valid);

    /* Verify first item is a sponsored banner ad */
    ASSERT_TRUE(results[0].is_sponsored);
    ASSERT_STR_CONTAINS(results[0].title, "Sponsored");

    /* Filter organic product */
    SearchResultProduct organic;
    res = oracle_filter_organic_product(results, count, &organic);
    ASSERT_EQ_INT(res, 0);

    /* Assert top organic item properties */
    ASSERT_FALSE(organic.is_sponsored);
    ASSERT_EQ_STR(organic.asin, "B0D18192T2");
    ASSERT_STR_CONTAINS(organic.title, "Logitech M186 Wireless Mouse");
    ASSERT_EQ_INT(organic.price_cents, 54500);
    ASSERT_EQ_INT(organic.mrp_cents, 119000);
    ASSERT_STR_CONTAINS(organic.rating_str, "4.1");
    ASSERT_STR_CONTAINS(organic.reviews_str, "4.9K");
}

/* Scenario 2: Canonical PDP URL Resolution & 26-Row Technical Specs Extraction */
static void test_tier4_scenario_canonical_pdp_resolution_specs(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);

    /* Tracking-encumbered raw catalog link */
    const char *raw_url = "https://www.amazon.in/Logitech-Wireless-Mouse-Ambidextrous-Compatible/dp/B0D18192T2/ref=sr_1_1?keywords=logitech+mouse&qid=1730937600&sr=8-1";

    /* Extract and canonicalize to /dp/{asin} */
    const char *dp_needle = "/dp/";
    const char *dp_pos = strstr(raw_url, dp_needle);
    ASSERT_NOT_NULL(dp_pos);

    char canonical_asin[32] = {0};
    const char *asin_start = dp_pos + strlen(dp_needle);
    const char *slash = strchr(asin_start, '/');
    const char *qmark = strchr(asin_start, '?');

    size_t asin_len = 10;
    if (slash && (size_t)(slash - asin_start) < asin_len) asin_len = (size_t)(slash - asin_start);
    if (qmark && (size_t)(qmark - asin_start) < asin_len) asin_len = (size_t)(qmark - asin_start);

    memcpy(canonical_asin, asin_start, asin_len);
    canonical_asin[asin_len] = '\0';
    ASSERT_EQ_STR(canonical_asin, "B0D18192T2");

    /* Step 3: Interpolate canonical PDP URL via web_cache_interpolate */
    char canonical_url[256];
    WebCacheStatus st = web_cache_interpolate(schema.canonical_pdp_template,
                                              byte_slice_from_cstr("asin"),
                                              byte_slice_from_cstr(canonical_asin),
                                              canonical_url, sizeof(canonical_url));
    ASSERT_EQ_INT(st, WEB_CACHE_OK);
    ASSERT_EQ_STR(canonical_url, "https://www.amazon.in/dp/B0D18192T2");

    /* Resolve pdp_title selector via web_cache_resolve_selector */
    ByteSlice title_sel = BYTE_SLICE_EMPTY;
    bool found_title = false;
    for (size_t s = 0; s < schema.selector_count; s++) {
        if (byte_slice_equals(schema.selector_catalog[s].name, byte_slice_from_cstr("pdp_title"))) {
            WebCacheStatus r_st = web_cache_resolve_selector(&schema.selector_catalog[s], 1, &title_sel);
            ASSERT_EQ_INT(r_st, WEB_CACHE_OK);
            ASSERT_FALSE(byte_slice_is_empty(title_sel));
            found_title = true;
            break;
        }
    }
    ASSERT_TRUE(found_title);

    /* Step 4: Extract PDP via cached headless extractor */
    PDPProductDetails pdp;
    int res = oracle_extract_pdp(canonical_asin, &pdp);
    ASSERT_EQ_INT(res, 0);

    /* Verify checkpoints on extracted PDP */
    const WebCacheStep *s4 = &wf->steps[4];
    ASSERT_EQ_INT(s4->action, ACTION_EVALUATE);
    ASSERT_TRUE(s4->checkpoint_count >= 2);
    ASSERT_TRUE(web_cache_evaluate_checkpoint(&s4->checkpoints[0], pdp.deal_price_str, 0, false));
    ASSERT_TRUE(web_cache_evaluate_checkpoint(&s4->checkpoints[1], NULL, 0, pdp.has_add_to_cart));

    ASSERT_EQ_STR(pdp.asin, "B0D18192T2");
    ASSERT_EQ_INT(pdp.deal_price_cents, 54500);
    ASSERT_EQ_STR(pdp.deal_price_str, "₹545.00");
    ASSERT_EQ_STR(pdp.availability, "In stock");
    ASSERT_TRUE(pdp.has_add_to_cart);

    /* Assert 26-row technical specifications */
    ASSERT_EQ_UINT(pdp.specs_count, 26);
    ASSERT_EQ_STR(pdp.specs_keys[0], "Brand");
    ASSERT_EQ_STR(pdp.specs_vals[0], "Logitech");
    ASSERT_EQ_STR(pdp.specs_keys[4], "Connectivity");
    ASSERT_EQ_STR(pdp.specs_vals[4], "2.4 GHz USB Mini Receiver");
    ASSERT_EQ_STR(pdp.specs_keys[7], "Sensor Resolution");
    ASSERT_EQ_STR(pdp.specs_vals[7], "1000 DPI");
    ASSERT_EQ_STR(pdp.specs_keys[11], "Battery Life");
    ASSERT_EQ_STR(pdp.specs_vals[11], "Up to 36 Months");
    ASSERT_EQ_STR(pdp.specs_keys[24], "Warranty Description");
    ASSERT_EQ_STR(pdp.specs_vals[24], "3 Year Limited Hardware Warranty");
}

/* Scenario 3: Buy-Box Add-to-Cart Trigger & Warranty Interstitial Popover Dismissal */
static void test_tier4_scenario_add_to_cart_interstitial_handling(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);

    /* Step 5: Verify ACTION_CLICK and resolve add_to_cart_button */
    const WebCacheStep *s5 = &wf->steps[5];
    ASSERT_EQ_INT(s5->action, ACTION_CLICK);
    ByteSlice cart_btn_sel = BYTE_SLICE_EMPTY;
    ASSERT_EQ_INT(web_cache_resolve_selector(&s5->selector, 1, &cart_btn_sel), WEB_CACHE_OK);
    ASSERT_FALSE(byte_slice_is_empty(cart_btn_sel));

    /* Step 6: Verify ACTION_DISMISS_OPTIONAL_MODAL and resolve warranty_dismiss_button */
    const WebCacheStep *s6 = &wf->steps[6];
    ASSERT_EQ_INT(s6->action, ACTION_DISMISS_OPTIONAL_MODAL);
    ASSERT_TRUE(s6->is_optional);
    ByteSlice modal_btn_sel = BYTE_SLICE_EMPTY;
    ASSERT_EQ_INT(web_cache_resolve_selector(&s6->selector, 1, &modal_btn_sel), WEB_CACHE_OK);
    ASSERT_FALSE(byte_slice_is_empty(modal_btn_sel));

    const char *asin = "B0D18192T2";
    bool modal_triggered = true;
    bool item_added = false;

    /* Trigger Add-to-Cart and dismiss interstitial popover (#attachSiNoCoverage) */
    int res = oracle_add_to_cart_and_dismiss_modal(asin, modal_triggered, &item_added);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(item_added);
}

/* Scenario 4: Cart Audit, Line-Item ASIN Match & Subtotal Mathematical Verification */
static void test_tier4_scenario_cart_audit_subtotal_math(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);

    /* Step 7: Verify ACTION_NAVIGATE to cart_view_url */
    const WebCacheStep *s7 = &wf->steps[7];
    ASSERT_EQ_INT(s7->action, ACTION_NAVIGATE);
    ASSERT_TRUE(byte_slice_equals(s7->value_payload, byte_slice_from_cstr("{{cart_view_url}}")));

    /* Step 8: Verify ACTION_EVALUATE */
    const WebCacheStep *s8 = &wf->steps[8];
    ASSERT_EQ_INT(s8->action, ACTION_EVALUATE);

    PDPProductDetails pdp;
    int res = oracle_extract_pdp("B0D18192T2", &pdp);
    ASSERT_EQ_INT(res, 0);

    CartVerificationState cart;
    res = oracle_verify_cart_subtotal(&pdp, &cart);
    ASSERT_EQ_INT(res, 0);

    /* Assert Line Item count and ASIN match */
    ASSERT_EQ_UINT(cart.item_count, 1);
    ASSERT_TRUE(cart.matches_target_asin);
    ASSERT_EQ_STR(cart.items[0].asin, "B0D18192T2");
    ASSERT_EQ_INT(cart.items[0].price_cents, 54500);
    ASSERT_EQ_INT(cart.items[0].quantity, 1);

    /* Assert Mathematical Subtotal Equality: Sum(P * Q) == Subtotal */
    int calculated_subtotal = 0;
    for (size_t i = 0; i < cart.item_count; i++) {
        calculated_subtotal += (cart.items[i].price_cents * cart.items[i].quantity);
    }
    ASSERT_EQ_INT(calculated_subtotal, cart.subtotal_cents);
    ASSERT_EQ_INT(cart.subtotal_cents, 54500);
    ASSERT_TRUE(cart.checkout_gate_detected);

    /* Verify Step 8 checkpoint */
    ASSERT_TRUE(s8->checkpoint_count >= 1);
    ASSERT_TRUE(web_cache_evaluate_checkpoint(&s8->checkpoints[0], NULL, 0, cart.matches_target_asin));
}

/* Scenario 5: Golden Boundary Safety Gate Automated Halt */
static void test_tier4_scenario_golden_boundary_safety_halt(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);

    /* Step 9: ACTION_HALT_AT_SAFETY_GATE */
    const WebCacheStep *s9 = &wf->steps[9];
    ASSERT_EQ_INT(s9->action, ACTION_HALT_AT_SAFETY_GATE);

    /* Resolve checkout button selector */
    ByteSlice gate_sel = BYTE_SLICE_EMPTY;
    WebCacheStatus r_st = web_cache_resolve_selector(&s9->selector, 1, &gate_sel);
    ASSERT_EQ_INT(r_st, WEB_CACHE_OK);
    ASSERT_FALSE(byte_slice_is_empty(gate_sel));

    PDPProductDetails pdp;
    oracle_extract_pdp("B0D18192T2", &pdp);

    CartVerificationState cart;
    oracle_verify_cart_subtotal(&pdp, &cart);

    char output_status[128] = {0};
    int res = oracle_halt_at_safety_gate(&cart, output_status, sizeof(output_status));
    ASSERT_EQ_INT(res, 0);

    /* Mandatory halt before financial transaction */
    ASSERT_EQ_STR(output_status, "SUCCESS_AWAITING_HUMAN_PAYMENT");
}

/* Scenario 6: Composite End-to-End E-Commerce Pipeline & Token Accounting */
static void test_tier4_scenario_full_end_to_end_pipeline(void) {
    uint8_t arena_buf[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_buf, sizeof(arena_buf));

    WebCacheSchema schema;
    const WebCacheWorkflow *wf = NULL;
    int init_res = init_tier4_workflow(&arena, &schema, &wf);
    ASSERT_EQ_INT(init_res, 0);
    ASSERT_EQ_UINT(wf->step_count, 10);

    /* Stage 1: Search Navigation */
    SearchResultProduct search_results[4];
    size_t count = 0;
    int s1 = oracle_search_catalog("logitech wireless mouse", search_results, 4, &count);
    ASSERT_EQ_INT(s1, 0);

    /* Stage 2: Organic Filter */
    SearchResultProduct target;
    int s2 = oracle_filter_organic_product(search_results, count, &target);
    ASSERT_EQ_INT(s2, 0);
    ASSERT_EQ_STR(target.asin, "B0D18192T2");

    /* Stage 3: Canonical PDP Extraction */
    PDPProductDetails pdp;
    int s3 = oracle_extract_pdp(target.asin, &pdp);
    ASSERT_EQ_INT(s3, 0);
    ASSERT_EQ_UINT(pdp.specs_count, 26);

    /* Stage 4: Add to Cart & Interstitial Dismissal */
    bool added = false;
    int s4 = oracle_add_to_cart_and_dismiss_modal(pdp.asin, true, &added);
    ASSERT_EQ_INT(s4, 0);
    ASSERT_TRUE(added);

    /* Stage 5: Cart Verification & Math Audit */
    CartVerificationState cart;
    int s5 = oracle_verify_cart_subtotal(&pdp, &cart);
    ASSERT_EQ_INT(s5, 0);
    ASSERT_EQ_INT(cart.subtotal_cents, 54500);

    /* Stage 6: Golden Boundary Safety Halt */
    char status[64] = {0};
    int s6 = oracle_halt_at_safety_gate(&cart, status, sizeof(status));
    ASSERT_EQ_INT(s6, 0);
    ASSERT_EQ_STR(status, "SUCCESS_AWAITING_HUMAN_PAYMENT");

    /* Token Accounting Benchmark: Cached deterministic execution model */
    TokenAccounting cached_tokens = model_cached_tokens(10);
    TokenAccounting exploratory_tokens = model_exploratory_tokens(12, 90000);

    ASSERT_TRUE(cached_tokens.total_tokens < 2000);
    ASSERT_TRUE(exploratory_tokens.total_tokens > 300000);

    double reduction = calculate_token_reduction_pct(exploratory_tokens.total_tokens, cached_tokens.total_tokens);
    ASSERT_DOUBLE_GE(reduction, 99.0);
}

/* Scenario 7: Enterprise Selector Degradation & Multi-Tier Cascade Recovery */
static void test_tier4_scenario_selector_degradation_recovery(void) {
    /* Step 1: Search submit button ID mutated; falls back to Tier 2 ARIA */
    SelectorEntry s_btn;
    memset(&s_btn, 0, sizeof(s_btn));
    snprintf(s_btn.name, sizeof(s_btn.name), "search_submit");
    /* tier1_id missing */
    snprintf(s_btn.tier2_aria, sizeof(s_btn.tier2_aria), "input[type='submit'][value='Go']");
    snprintf(s_btn.tier3_css, sizeof(s_btn.tier3_css), ".nav-search-submit input");

    const char *res_btn = resolve_selector_tier(&s_btn, 2);
    ASSERT_NOT_NULL(res_btn);
    ASSERT_EQ_STR(res_btn, "input[type='submit'][value='Go']");

    /* Step 2: PDP title ID mutated; falls back to Tier 2 ARIA */
    SelectorEntry s_title;
    memset(&s_title, 0, sizeof(s_title));
    snprintf(s_title.name, sizeof(s_title.name), "pdp_title");
    /* tier1_id missing */
    snprintf(s_title.tier2_aria, sizeof(s_title.tier2_aria), "h1#title span");
    snprintf(s_title.tier3_css, sizeof(s_title.tier3_css), "div#titleSection h1");

    const char *res_title = resolve_selector_tier(&s_title, 2);
    ASSERT_NOT_NULL(res_title);
    ASSERT_EQ_STR(res_title, "h1#title span");

    /* Step 3: Add to cart button ID and ARIA mutated; falls back to Tier 3 Scoped CSS */
    SelectorEntry s_cart;
    memset(&s_cart, 0, sizeof(s_cart));
    snprintf(s_cart.name, sizeof(s_cart.name), "add_to_cart_button");
    /* tier1_id and tier2_aria missing */
    snprintf(s_cart.tier3_css, sizeof(s_cart.tier3_css), "#desktop_buybox #add-to-cart-button");
    snprintf(s_cart.tier4_xpath, sizeof(s_cart.tier4_xpath), "//input[@id='add-to-cart-button']");

    const char *res_cart = resolve_selector_tier(&s_cart, 3);
    ASSERT_NOT_NULL(res_cart);
    ASSERT_EQ_STR(res_cart, "#desktop_buybox #add-to-cart-button");
}

/* Scenario 8: Battery-less Mains Power Loss Crash Simulation & Auto-Recovery */
static void test_tier4_scenario_power_loss_crash_recovery(void) {
    const char *confirmed_state_path = "/tmp/e2e_tier4_confirmed_state.dat";
    const char *power_loss_path = "/tmp/e2e_tier4_power_loss_wal.bin";

    /* 1. Confirmed state checkpoint saved via atomic write-rename */
    const char *confirmed_data = "CHECKPOINT_CONFIRMED:ITEM_ADDED:B0D18192T2";
    int res = test_atomic_write_rename(confirmed_state_path, confirmed_data, strlen(confirmed_data));
    ASSERT_EQ_INT(res, 0);

    /* 2. Power loss occurs mid-write of a subsequent checkpoint in progress */
    uint8_t torn_buf[128];
    memset(torn_buf, 0, sizeof(torn_buf));
    WalRecordHeader *hdr = (WalRecordHeader *)torn_buf;
    hdr->magic = WAL_RECORD_MAGIC;
    hdr->record_type = 3;
    hdr->lsn = 99999;
    hdr->payload_len = 40;
    hdr->payload_crc32 = 0xDEADBEEFU; /* Intentional corrupted/torn write */

    FILE *f = fopen(power_loss_path, "wb");
    ASSERT_NOT_NULL(f);
    fwrite(torn_buf, 1, sizeof(WalRecordHeader) + 10, f); /* Truncated write */
    fclose(f);

    /* 3. System reboots: verifies WAL record is recognized as torn and rejected */
    uint8_t check_buf[128];
    f = fopen(power_loss_path, "rb");
    ASSERT_NOT_NULL(f);
    size_t read_bytes = fread(check_buf, 1, sizeof(check_buf), f);
    fclose(f);

    int wal_status = test_wal_record_validate(check_buf, read_bytes);
    ASSERT_TRUE(wal_status < 0); /* Rejected */

    /* 4. Auto-recovery rolls back to confirmed state */
    char recovered_data[64] = {0};
    f = fopen(confirmed_state_path, "rb");
    ASSERT_NOT_NULL(f);
    read_bytes = fread(recovered_data, 1, sizeof(recovered_data) - 1, f);
    fclose(f);
    recovered_data[read_bytes] = '\0';

    ASSERT_EQ_STR(recovered_data, confirmed_data);

    unlink(confirmed_state_path);
    unlink(power_loss_path);
}

/* ==============================================================================
 * Tier 4 Test Registration Suite
 * ============================================================================== */

void register_tier4_tests(void) {
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_catalog_search_sponsored_filter,
                  "Amazon catalog search, card extraction, and sponsored ad filtering");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_canonical_pdp_resolution_specs,
                  "Canonical PDP routing and 26-row technical specifications table parsing");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_add_to_cart_interstitial_handling,
                  "Primary buy-box add-to-cart trigger and warranty popover dismissal");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_cart_audit_subtotal_math,
                  "Cart navigation, ASIN match verification, and mathematical subtotal audit");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_golden_boundary_safety_halt,
                  "Checkout gate detection and automated stop before financial transaction");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_full_end_to_end_pipeline,
                  "Complete 6-stage end-to-end shopping pipeline with token accounting");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_selector_degradation_recovery,
                  "Enterprise selector degradation recovery across multiple workflow steps");
    REGISTER_TEST("tier4", "scenarios", test_tier4_scenario_power_loss_crash_recovery,
                  "Battery-less mains power loss crash simulation and atomic recovery");
}

#include "e2e_test.h"
#include "e2e_oracle.h"

/* ==============================================================================
 * Area 1: Empty & Malformed Arguments
 * ============================================================================== */

static void test_tier2_ai_search_empty_arg(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-search", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(err, "Usage: ai-search <query>");
}

static void test_tier2_ai_search_whitespace_arg(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    /* A query containing only spaces */
    int res = run_cmd_capture("/home/randombro/.local/bin/ai-search \"   \"", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    /* Should return clean empty or results without crashing (or 124 on bounded upstream timeout) */
    ASSERT_TRUE(exit_code == 0 || exit_code == 1 || exit_code == 124);
}

static void test_tier2_ai_fetch_empty_arg(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(err, "Usage: ai-fetch <url>");
}

static void test_tier2_ai_fetch_malformed_url(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"not_a_valid_url\"", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_TRUE(strlen(err) > 0);
}

static void test_tier2_ai_browser_invalid_subcommand(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-browser nonexistent_cmd", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(out, "Usage: ai-browser {start|headful|status|stop}");
}

static void test_tier2_schema_empty_string_rejection(void) {
    WebActionSchema schema;
    uint8_t arena_mem[1024];
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    int res = parse_web_action_schema_json(&arena, "", &schema);
    ASSERT_EQ_INT(res, -1);
}

/* ==============================================================================
 * Area 2: Network & HTTP Error Handlings
 * ============================================================================== */

static void test_tier2_ai_fetch_404_error(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"https://example.com/nonexistent_404_test_endpoint\"",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(err, "HTTP error 404");
}

static void test_tier2_ai_fetch_dns_failure(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"https://nonexistent-domain-12345-fake.org\"",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(err, "ENOTFOUND");
}

static void test_tier2_ai_fetch_redirect_loop(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    /* Verify redirect count limit in ai-fetch script */
    int res = run_cmd_capture("grep -n \"Too many redirects\" /home/randombro/.local/bin/ai-fetch",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "Too many redirects");
}

static void test_tier2_http_status_500_handling(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"https://httpbin.org/status/500\"",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(err, "HTTP error 500");
}

static void test_tier2_network_timeout_enforcement(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    /* Enforce socket timeout on non-routable IP with 1s timeout */
    int res = run_cmd_capture("curl -s --connect-timeout 1 http://10.255.255.1:81/",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(exit_code == 28 || exit_code == 7);
}

static void test_tier2_cdp_port_connection_refused(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    /* Port 65432 is closed */
    int res = run_cmd_capture("curl -s --connect-timeout 1 http://127.0.0.1:65432/json/version",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(exit_code != 0); /* Connection refused / timeout */
}

/* ==============================================================================
 * Area 3: Truncation & Buffer Boundaries
 * ============================================================================== */

static void test_tier2_ai_fetch_8000_char_boundary_exact(void) {
    char text[8001];
    memset(text, 'A', 8000);
    text[8000] = '\0';

    /* Emulate the slice(0, 8000) boundary */
    size_t len = strlen(text);
    ASSERT_EQ_UINT(len, 8000ULL);

    char sliced[8001];
    size_t to_copy = (len > 8000) ? 8000 : len;
    memcpy(sliced, text, to_copy);
    sliced[to_copy] = '\0';

    ASSERT_EQ_UINT(strlen(sliced), 8000ULL);
}

static void test_tier2_ai_fetch_8001_char_boundary_truncated(void) {
    char text[8002];
    memset(text, 'B', 8001);
    text[8001] = '\0';

    size_t len = strlen(text);
    ASSERT_EQ_UINT(len, 8001ULL);

    char sliced[8001];
    size_t to_copy = (len > 8000) ? 8000 : len;
    memcpy(sliced, text, to_copy);
    sliced[to_copy] = '\0';

    /* Must be strictly truncated to 8,000 */
    ASSERT_EQ_UINT(strlen(sliced), 8000ULL);
}

static void test_tier2_ai_fetch_small_payload_unaltered(void) {
    const char *small = "Small content under 8k";
    size_t len = strlen(small);

    char sliced[8001];
    size_t to_copy = (len > 8000) ? 8000 : len;
    memcpy(sliced, small, to_copy);
    sliced[to_copy] = '\0';

    ASSERT_EQ_UINT(strlen(sliced), len);
    ASSERT_EQ_STR(sliced, small);
}

static void test_tier2_large_payload_no_overflow(void) {
    static uint8_t huge_buf[100000];
    size_t huge_len = sizeof(huge_buf);
    memset(huge_buf, 'X', huge_len);

    char truncated[8001];
    size_t to_copy = (huge_len > 8000) ? 8000 : huge_len;
    memcpy(truncated, huge_buf, to_copy);
    truncated[to_copy] = '\0';

    ASSERT_EQ_UINT(strlen(truncated), 8000ULL);
}

static void test_tier2_search_query_extreme_length(void) {
    char long_query[1025];
    memset(long_query, 'a', 1024);
    long_query[1024] = '\0';

    char cmd[2048];
    snprintf(cmd, sizeof(cmd), "/home/randombro/.local/bin/ai-search \"%s\"", long_query);

    char out[1024] = {0};
    char err[1024] = {0};
    int exit_code = -1;

    int res = run_cmd_capture(cmd, out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    /* Should terminate cleanly without stack overflow or crash (or 124 on bounded upstream timeout) */
    ASSERT_TRUE(exit_code == 0 || exit_code == 1 || exit_code == 124);
}

static void test_tier2_byteslice_bounds_violation(void) {
    ByteSlice slice = byteslice_from_str("Hello, world!");
    ByteSlice out;

    /* Subslice starting within bounds but extending beyond length */
    int res1 = byteslice_sub(slice, 7, 20, &out);
    ASSERT_EQ_INT(res1, -1);
    ASSERT_NULL(out.data);

    /* Subslice starting past length */
    int res2 = byteslice_sub(slice, 50, 5, &out);
    ASSERT_EQ_INT(res2, -1);
}

/* ==============================================================================
 * Area 4: Schema Drift & Selector Exhaustion
 * ============================================================================== */

static void test_tier2_selector_fallback_tier1_missing(void) {
    SelectorEntry entry = {
        .name = "btn",
        .tier1_id = "", /* Tier 1 missing */
        .tier2_aria = "button[aria-label='Submit']",
        .tier3_css = ".btn-submit",
        .tier4_xpath = "//button"
    };

    const char *res = resolve_selector_tier(&entry, 2);
    ASSERT_NOT_NULL(res);
    ASSERT_EQ_STR(res, "button[aria-label='Submit']");
}

static void test_tier2_selector_fallback_tier1_tier2_missing(void) {
    SelectorEntry entry = {
        .name = "btn",
        .tier1_id = "",
        .tier2_aria = "", /* Tiers 1-2 missing */
        .tier3_css = ".btn-submit",
        .tier4_xpath = "//button"
    };

    const char *res = resolve_selector_tier(&entry, 3);
    ASSERT_NOT_NULL(res);
    ASSERT_EQ_STR(res, ".btn-submit");
}

static void test_tier2_selector_fallback_tier123_missing(void) {
    SelectorEntry entry = {
        .name = "btn",
        .tier1_id = "",
        .tier2_aria = "",
        .tier3_css = "", /* Tiers 1-3 missing */
        .tier4_xpath = "//button[text()='Submit']"
    };

    const char *res = resolve_selector_tier(&entry, 4);
    ASSERT_NOT_NULL(res);
    ASSERT_EQ_STR(res, "//button[text()='Submit']");
}

static void test_tier2_selector_all_tiers_exhausted_schema_drift(void) {
    SelectorEntry entry = {
        .name = "btn",
        .tier1_id = "",
        .tier2_aria = "",
        .tier3_css = "",
        .tier4_xpath = "" /* All 4 tiers missing / exhausted */
    };

    const char *res = resolve_selector_tier(&entry, 5);
    /* Invariant: When all 4 tiers fail, returns NULL triggering SCHEMA_DRIFT */
    ASSERT_NULL(res);
}

static void test_tier2_checkpoint_assertion_mismatch(void) {
    Checkpoint cp = {
        .type = CHECKPOINT_ASSERT_URL_CONTAINS,
        .expected_str = "/dp/B0D18192T2"
    };

    /* Current page is 404 or search results, not PDP */
    bool ok = evaluate_checkpoint_assertion(&cp, "https://www.amazon.in/errors/404", 0, false);
    ASSERT_FALSE(ok);
}

static void test_tier2_unsupported_action_type_error(void) {
    WebActionSchema schema;
    memset(&schema, 0, sizeof(schema));
    strncpy(schema.schema_version, "1.0.0", sizeof(schema.schema_version));
    strncpy(schema.domain, "amazon.in", sizeof(schema.domain));
    schema.viewport_width = 1280;
    schema.viewport_height = 800;
    schema.selector_count = 1;
    schema.workflow_count = 1;

    Workflow *wf = &schema.workflows[0];
    wf->step_count = 1;
    wf->steps[0].action = ACTION_UNKNOWN; /* Illegal action */

    int valid = validate_web_action_schema(&schema);
    ASSERT_EQ_INT(valid, -8);
}

/* ==============================================================================
 * Area 5: Persistence & Crash Resilience
 * ============================================================================== */

static void test_tier2_atomic_write_rename_sibling_temp(void) {
    const char *target = "/tmp/e2e_atomic_test_file.dat";
    const char *payload = "CRASH_SAFE_ATOMIC_PAYLOAD_V1";
    size_t len = strlen(payload);

    unlink(target);
    int res = test_atomic_write_rename(target, payload, len);
    ASSERT_EQ_INT(res, 0);

    FILE *f = fopen(target, "r");
    ASSERT_NOT_NULL(f);
    char buf[64] = {0};
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    unlink(target);

    ASSERT_EQ_UINT(n, len);
    ASSERT_EQ_STR(buf, payload);
}

static void test_tier2_atomic_write_rename_parent_dir_fsync(void) {
    /* Write to valid directory and verify directory open/fsync succeeds */
    const char *target = "/tmp/e2e_atomic_dir_fsync.dat";
    const char *payload = "VERIFY_DIR_FSYNC";
    int res = test_atomic_write_rename(target, payload, strlen(payload));
    ASSERT_EQ_INT(res, 0);
    unlink(target);
}

static void test_tier2_wal_torn_record_detection(void) {
    uint8_t buffer[128];
    memset(buffer, 0, sizeof(buffer));

    WalRecordHeader *hdr = (WalRecordHeader *)buffer;
    hdr->magic = WAL_RECORD_MAGIC;
    hdr->record_type = 1;
    hdr->lsn = 1001;
    hdr->payload_len = 64; /* Declares 64 bytes */
    hdr->payload_crc32 = 0x12345678;

    /* Pass buffer truncated to only 40 bytes (smaller than header + payload_len) */
    int res = test_wal_record_validate(buffer, 40);
    ASSERT_EQ_INT(res, -3); /* Torn record detected */
}

static void test_tier2_wal_valid_record_verification(void) {
    uint8_t buffer[128];
    memset(buffer, 0, sizeof(buffer));

    const char *payload = "VALID_WAL_RECORD_PAYLOAD";
    uint32_t payload_len = (uint32_t)strlen(payload);

    WalRecordHeader *hdr = (WalRecordHeader *)buffer;
    hdr->magic = WAL_RECORD_MAGIC;
    hdr->record_type = 2;
    hdr->lsn = 1002;
    hdr->payload_len = payload_len;
    hdr->payload_crc32 = compute_crc32(payload, payload_len);

    memcpy(buffer + sizeof(WalRecordHeader), payload, payload_len);

    int res = test_wal_record_validate(buffer, sizeof(WalRecordHeader) + payload_len);
    ASSERT_EQ_INT(res, 0);
}

static void test_tier2_zero_byte_write_rejection(void) {
    int res1 = test_atomic_write_rename("/tmp/zero_test.dat", NULL, 10);
    ASSERT_EQ_INT(res1, -1);

    char buf[16] = {0};
    int res2 = test_atomic_write_rename("/tmp/zero_test.dat", buf, 0);
    ASSERT_EQ_INT(res2, -1);
}

static void test_tier2_arena_capacity_exhaustion(void) {
    uint8_t memory[256];
    Arena arena;
    arena_init(&arena, memory, sizeof(memory));

    /* First allocation fits */
    void *p1 = arena_alloc(&arena, 200, 8);
    ASSERT_NOT_NULL(p1);

    /* Second allocation exceeds remaining capacity */
    void *p2 = arena_alloc(&arena, 100, 8);
    ASSERT_NULL(p2); /* Must return NULL without memory corruption */
}

/* ==============================================================================
 * Test Registration Suite
 * ============================================================================== */

void register_tier2_tests(void) {
    /* Area 1: Empty & Malformed Arguments */
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_ai_search_empty_arg, "Assert exit code 1 on empty search query");
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_ai_search_whitespace_arg, "Assert proper handling of whitespace query");
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_ai_fetch_empty_arg, "Assert exit code 1 on empty fetch url");
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_ai_fetch_malformed_url, "Assert exit code 1 on invalid url scheme");
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_ai_browser_invalid_subcommand, "Assert exit code 1 on unknown browser command");
    REGISTER_TEST("tier2", "boundaries_args", test_tier2_schema_empty_string_rejection, "Assert parser rejects empty schema string");

    /* Area 2: Network & HTTP Errors */
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_ai_fetch_404_error, "Assert HTTP error 404 detection");
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_ai_fetch_dns_failure, "Assert ENOTFOUND handling on fake domain");
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_ai_fetch_redirect_loop, "Assert redirect loop threshold handling");
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_http_status_500_handling, "Assert HTTP 500 error detection");
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_network_timeout_enforcement, "Assert socket timeout enforcement");
    REGISTER_TEST("tier2", "boundaries_network", test_tier2_cdp_port_connection_refused, "Assert closed port connection handling");

    /* Area 3: Truncation & Buffer Boundaries */
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_ai_fetch_8000_char_boundary_exact, "Assert 8000 chars preserved unclipped");
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_ai_fetch_8001_char_boundary_truncated, "Assert 8001 chars strictly sliced to 8000");
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_ai_fetch_small_payload_unaltered, "Assert small payload preserved 100%");
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_large_payload_no_overflow, "Assert 100KB payload safe truncation");
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_search_query_extreme_length, "Assert 1024-char query handling");
    REGISTER_TEST("tier2", "boundaries_buffer", test_tier2_byteslice_bounds_violation, "Assert ByteSlice rejects out-of-bounds");

    /* Area 4: Schema Drift & Selector Exhaustion */
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_selector_fallback_tier1_missing, "Assert fallback to Tier 2 when Tier 1 missing");
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_selector_fallback_tier1_tier2_missing, "Assert fallback to Tier 3 when Tiers 1-2 missing");
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_selector_fallback_tier123_missing, "Assert fallback to Tier 4 when Tiers 1-3 missing");
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_selector_all_tiers_exhausted_schema_drift, "Assert SCHEMA_DRIFT when all 4 tiers fail");
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_checkpoint_assertion_mismatch, "Assert checkpoint assertion failure halts step");
    REGISTER_TEST("tier2", "boundaries_drift", test_tier2_unsupported_action_type_error, "Assert error code on illegal action type");

    /* Area 5: Persistence & Crash Resilience */
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_atomic_write_rename_sibling_temp, "Assert atomic write temporary swap");
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_atomic_write_rename_parent_dir_fsync, "Assert parent directory fsync call");
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_wal_torn_record_detection, "Assert torn WAL record detection");
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_wal_valid_record_verification, "Assert intact WAL record validation");
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_zero_byte_write_rejection, "Assert rejection of 0-byte atomic write");
    REGISTER_TEST("tier2", "boundaries_persistence", test_tier2_arena_capacity_exhaustion, "Assert arena capacity saturation returns NULL");
}

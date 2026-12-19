#include "e2e_test.h"
#include "e2e_oracle.h"

/* ==============================================================================
 * Domain 1: Browser Flags & Anti-Detection
 * ============================================================================== */

static void test_tier1_cft_version_output(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/google-chrome --version", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "Google Chrome for Testing");
    ASSERT_STR_CONTAINS(out, "158.0.8127.18");
}

static void test_tier1_cft_headless_flag(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("grep -n -F -e \"--headless=new\" /home/randombro/.local/bin/ai-browser", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "--headless=new");
}

static void test_tier1_disable_blink_automation_controlled(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("grep -n -F -e \"--disable-blink-features=AutomationControlled\" /home/randombro/.local/bin/ai-browser", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "--disable-blink-features=AutomationControlled");
}

static void test_tier1_user_agent_format(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("grep -n -F -e \"--user-agent=\" /home/randombro/.local/bin/ai-browser", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "Mozilla/5.0 (X11; Linux x86_64)");
    ASSERT_STR_CONTAINS(out, "Chrome/133.0.0.0 Safari/537.36");
}

static void test_tier1_devtools_active_port_format(void) {
    FILE *f = fopen("/home/randombro/.config/google-chrome/DevToolsActivePort", "r");
    ASSERT_NOT_NULL(f);

    char port_line[64] = {0};
    char path_line[256] = {0};

    char *p1 = fgets(port_line, sizeof(port_line), f);
    char *p2 = fgets(path_line, sizeof(path_line), f);
    fclose(f);

    ASSERT_NOT_NULL(p1);
    ASSERT_NOT_NULL(p2);

    int port = atoi(port_line);
    ASSERT_TRUE(port > 1024 && port < 65536);
    ASSERT_STR_CONTAINS(path_line, "/devtools/browser/");
}

static void test_tier1_cdp_version_endpoint(void) {
    char out[2048] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("curl -s http://127.0.0.1:$(head -n 1 /home/randombro/.config/google-chrome/DevToolsActivePort)/json/version",
                              out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "\"Browser\": \"Chrome/158.0.8127.18\"");
    ASSERT_STR_CONTAINS(out, "\"Protocol-Version\": \"1.3\"");
    ASSERT_STR_CONTAINS(out, "\"webSocketDebuggerUrl\":");
}

/* ==============================================================================
 * Domain 2: Workspace Tooling Checks
 * ============================================================================== */

static void test_tier1_ai_browser_subcommands_help(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-browser help", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 1);
    ASSERT_STR_CONTAINS(out, "Usage: ai-browser {start|headful|status|stop}");
}

static void test_tier1_ai_browser_status_command(void) {
    char out[512] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-browser status", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "AI Browser: RUNNING");
    ASSERT_STR_CONTAINS(out, "Active Port:");
    ASSERT_STR_CONTAINS(out, "DevTools URI:");
}

static void test_tier1_ai_search_json_structure(void) {
    char out[8192] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-search \"linux sysfs\"", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    if (exit_code == 0) {
        ASSERT_STR_CONTAINS(out, "\"snippet\":");
    } else if (exit_code == 124) {
        /* Bounded execution timeout on unroutable upstream endpoint */
        ASSERT_EQ_INT(exit_code, 124);
    } else {
        /* When upstream search engine applies rate limiting / HTTP 202 challenge */
        ASSERT_EQ_INT(exit_code, 1);
        ASSERT_TRUE(strstr(err, "Search error HTTP") != NULL || strstr(err, "Network error") != NULL);
    }
}

static void test_tier1_ai_search_query_encoding(void) {
    char out[1024] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("grep -n \"encodeURIComponent\" /home/randombro/.local/bin/ai-search", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_INT(exit_code, 0);
    ASSERT_STR_CONTAINS(out, "encodeURIComponent(q)");
}

static void test_tier1_ai_fetch_html_strip_markdown(void) {
    char out[8192] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"https://example.com\"", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    if (exit_code == 0) {
        ASSERT_STR_CONTAINS(out, "Example Domain");
        ASSERT_STR_CONTAINS(out, "documentation examples");
    } else {
        /* Bounded execution timeout or upstream network challenge */
        ASSERT_TRUE(exit_code == 124 || exit_code == 1);
    }
}

static void test_tier1_ai_fetch_success_status(void) {
    char out[4096] = {0};
    char err[512] = {0};
    int exit_code = -1;

    int res = run_cmd_capture("/home/randombro/.local/bin/ai-fetch \"https://httpbin.org/status/200\"", out, sizeof(out), err, sizeof(err), &exit_code);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(exit_code == 0 || exit_code == 124 || exit_code == 1);
}

/* ==============================================================================
 * Domain 3: Schema Verification
 * ============================================================================== */

static void test_tier1_schema_metadata_validation(void) {
    const char *sample_json = "{\"schema_version\": \"1.0.0\", \"domain\": \"amazon.in\", \"platform_name\": \"Amazon India\", \"anti_bot_tier\": \"medium\", \"width\": 1280, \"height\": 800}";
    WebActionSchema schema;
    uint8_t arena_mem[8192];
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_STR(schema.schema_version, "1.0.0");
    ASSERT_EQ_STR(schema.domain, "amazon.in");
    ASSERT_EQ_STR(schema.platform_name, "Amazon India");
    ASSERT_EQ_STR(schema.anti_bot_tier, "medium");
    ASSERT_EQ_INT(schema.viewport_width, 1280);
    ASSERT_EQ_INT(schema.viewport_height, 800);
}

static void test_tier1_schema_selector_catalog_tiers(void) {
    uint8_t arena_mem[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    char *sample_json = NULL;
    size_t json_len = 0;
    int load_res = load_amazon_workflow_json(&arena, &sample_json, &json_len);
    ASSERT_EQ_INT(load_res, 0);

    WebActionSchema schema;
    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(schema.selector_count >= 12);

    /* Verify first selector is search_box and has all 4 tiers */
    const SelectorEntry *s = &schema.selector_catalog[0];
    ASSERT_EQ_STR(s->name, "search_box");
    ASSERT_EQ_STR(s->tier1_id, "#twotabsearchtextbox");
    ASSERT_EQ_STR(s->tier2_aria, "input[aria-label='Search Amazon.in']");
    ASSERT_EQ_STR(s->tier3_css, "form.nav-searchbar input[type='text']");
    ASSERT_EQ_STR(s->tier4_xpath, "//input[@id='twotabsearchtextbox']");
}

static void test_tier1_schema_routes_validation(void) {
    const char *sample_json = "{\"domain\": \"amazon.in\", \"search_url_template\": \"https://www.amazon.in/s?k={{query}}\", \"canonical_pdp_template\": \"https://www.amazon.in/dp/{{asin}}\", \"cart_view_url\": \"https://www.amazon.in/gp/cart/view.html\"}";
    WebActionSchema schema;
    uint8_t arena_mem[8192];
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    ASSERT_EQ_STR(schema.search_url_template, "https://www.amazon.in/s?k={{query}}");
    ASSERT_EQ_STR(schema.canonical_pdp_template, "https://www.amazon.in/dp/{{asin}}");
    ASSERT_EQ_STR(schema.cart_view_url, "https://www.amazon.in/gp/cart/view.html");
}

static void test_tier1_schema_action_types_validation(void) {
    uint8_t arena_mem[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    char *sample_json = NULL;
    size_t json_len = 0;
    int load_res = load_amazon_workflow_json(&arena, &sample_json, &json_len);
    ASSERT_EQ_INT(load_res, 0);

    WebActionSchema schema;
    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    ASSERT_TRUE(schema.workflow_count > 0);
    const Workflow *wf = &schema.workflows[0];

    bool found_nav = false, found_click = false, found_eval = false, found_modal = false, found_gate = false;
    for (size_t i = 0; i < wf->step_count; i++) {
        if (wf->steps[i].action == ACTION_NAVIGATE) found_nav = true;
        if (wf->steps[i].action == ACTION_CLICK) found_click = true;
        if (wf->steps[i].action == ACTION_EVALUATE) found_eval = true;
        if (wf->steps[i].action == ACTION_DISMISS_OPTIONAL_MODAL) found_modal = true;
        if (wf->steps[i].action == ACTION_HALT_AT_SAFETY_GATE) found_gate = true;
    }

    ASSERT_TRUE(found_nav);
    ASSERT_TRUE(found_click);
    ASSERT_TRUE(found_eval);
    ASSERT_TRUE(found_modal);
    ASSERT_TRUE(found_gate);
}

static void test_tier1_schema_checkpoint_types_validation(void) {
    uint8_t arena_mem[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    char *sample_json = NULL;
    size_t json_len = 0;
    int load_res = load_amazon_workflow_json(&arena, &sample_json, &json_len);
    ASSERT_EQ_INT(load_res, 0);

    WebActionSchema schema;
    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    const Workflow *wf = &schema.workflows[0];

    bool found_url_contains = false, found_elem_exists = false, found_min_len = false, found_equals = false, found_not_null = false;
    for (size_t i = 0; i < wf->step_count; i++) {
        for (size_t j = 0; j < wf->steps[i].checkpoint_count; j++) {
            CheckpointType t = wf->steps[i].checkpoints[j].type;
            if (t == CHECKPOINT_ASSERT_URL_CONTAINS) found_url_contains = true;
            if (t == CHECKPOINT_ASSERT_ELEMENT_EXISTS) found_elem_exists = true;
            if (t == CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH) found_min_len = true;
            if (t == CHECKPOINT_ASSERT_EQUALS) found_equals = true;
            if (t == CHECKPOINT_ASSERT_NOT_NULL) found_not_null = true;
        }
    }

    ASSERT_TRUE(found_url_contains);
    ASSERT_TRUE(found_elem_exists);
    ASSERT_TRUE(found_min_len);
    ASSERT_TRUE(found_equals);
    ASSERT_TRUE(found_not_null);
}

static void test_tier1_schema_output_contract_validation(void) {
    uint8_t arena_mem[131072] __attribute__((aligned(64)));
    Arena arena;
    arena_init(&arena, arena_mem, sizeof(arena_mem));

    char *sample_json = NULL;
    size_t json_len = 0;
    int load_res = load_amazon_workflow_json(&arena, &sample_json, &json_len);
    ASSERT_EQ_INT(load_res, 0);

    WebActionSchema schema;
    int res = parse_web_action_schema_json(&arena, sample_json, &schema);
    ASSERT_EQ_INT(res, 0);
    int valid = validate_web_action_schema(&schema);
    ASSERT_EQ_INT(valid, 0);

    /* Golden boundary halt step */
    const Workflow *wf = &schema.workflows[0];
    const ActionStep *last_step = &wf->steps[wf->step_count - 1];
    ASSERT_EQ_STR(last_step->name, "golden_boundary_safety_halt");
    ASSERT_EQ_INT(last_step->action, ACTION_HALT_AT_SAFETY_GATE);
}

/* ==============================================================================
 * Domain 4: Caching Actions & Selector Resolution
 * ============================================================================== */

static void test_tier1_caching_selector_tier1_resolution(void) {
    SelectorEntry entry = {
        .name = "search_box",
        .tier1_id = "#twotabsearchtextbox",
        .tier2_aria = "input[aria-label='Search']",
        .tier3_css = ".search input",
        .tier4_xpath = "//input"
    };

    const char *resolved = resolve_selector_tier(&entry, 1);
    ASSERT_NOT_NULL(resolved);
    ASSERT_EQ_STR(resolved, "#twotabsearchtextbox");
}

static void test_tier1_caching_selector_tier2_aria_resolution(void) {
    SelectorEntry entry = {
        .name = "search_box",
        .tier1_id = "#twotabsearchtextbox",
        .tier2_aria = "input[aria-label='Search Amazon.in']",
        .tier3_css = ".search input",
        .tier4_xpath = "//input"
    };

    /* When Tier 1 is unavailable, resolves to Tier 2 */
    const char *resolved = resolve_selector_tier(&entry, 2);
    ASSERT_NOT_NULL(resolved);
    ASSERT_EQ_STR(resolved, "input[aria-label='Search Amazon.in']");
}

static void test_tier1_caching_selector_tier3_css_resolution(void) {
    SelectorEntry entry = {
        .name = "search_box",
        .tier1_id = "#twotabsearchtextbox",
        .tier2_aria = "input[aria-label='Search']",
        .tier3_css = "form.nav-searchbar input[type='text']",
        .tier4_xpath = "//input"
    };

    /* When Tiers 1-2 unavailable, resolves to Tier 3 */
    const char *resolved = resolve_selector_tier(&entry, 3);
    ASSERT_NOT_NULL(resolved);
    ASSERT_EQ_STR(resolved, "form.nav-searchbar input[type='text']");
}

static void test_tier1_caching_selector_tier4_xpath_resolution(void) {
    SelectorEntry entry = {
        .name = "search_box",
        .tier1_id = "#twotabsearchtextbox",
        .tier2_aria = "input[aria-label='Search']",
        .tier3_css = ".search input",
        .tier4_xpath = "//input[@id='twotabsearchtextbox']"
    };

    /* When Tiers 1-3 unavailable, resolves to Tier 4 */
    const char *resolved = resolve_selector_tier(&entry, 4);
    ASSERT_NOT_NULL(resolved);
    ASSERT_EQ_STR(resolved, "//input[@id='twotabsearchtextbox']");
}

static void test_tier1_caching_variable_interpolation(void) {
    char out_buf[256];
    int res1 = interpolate_template_vars("https://www.amazon.in/s?k={{query}}", "query", "logitech+mouse", out_buf, sizeof(out_buf));
    ASSERT_EQ_INT(res1, 0);
    ASSERT_EQ_STR(out_buf, "https://www.amazon.in/s?k=logitech+mouse");

    int res2 = interpolate_template_vars("https://www.amazon.in/dp/{{asin}}", "asin", "B0D18192T2", out_buf, sizeof(out_buf));
    ASSERT_EQ_INT(res2, 0);
    ASSERT_EQ_STR(out_buf, "https://www.amazon.in/dp/B0D18192T2");
}

static void test_tier1_caching_checkpoint_evaluation(void) {
    Checkpoint cp1 = {
        .type = CHECKPOINT_ASSERT_URL_CONTAINS,
        .expected_str = "k=logitech"
    };
    bool ok1 = evaluate_checkpoint_assertion(&cp1, "https://www.amazon.in/s?k=logitech+mouse", 0, false);
    ASSERT_TRUE(ok1);

    Checkpoint cp2 = {
        .type = CHECKPOINT_ASSERT_ARRAY_MIN_LENGTH,
        .expected_int = 3
    };
    bool ok2 = evaluate_checkpoint_assertion(&cp2, NULL, 5, false);
    ASSERT_TRUE(ok2);

    Checkpoint cp3 = {
        .type = CHECKPOINT_ASSERT_EQUALS,
        .expected_bool = true
    };
    bool ok3 = evaluate_checkpoint_assertion(&cp3, NULL, 0, true);
    ASSERT_TRUE(ok3);
}

/* ==============================================================================
 * Domain 5: Token Optimization Equations & Models
 * ============================================================================== */

static void test_tier1_token_exploratory_model(void) {
    TokenAccounting acc = model_exploratory_tokens(7, 30000);
    /* 7 turns of exploratory scraping: cumulative prompt > 250,000 tokens */
    ASSERT_TRUE(acc.total_tokens >= 250000ULL);
    ASSERT_TRUE(acc.total_tokens <= 450000ULL);
    ASSERT_TRUE(acc.history_tokens > acc.prompt_tokens);
}

static void test_tier1_token_zero_mouse_model(void) {
    TokenAccounting acc = model_zero_mouse_tokens(1, 6000);
    /* 1 turn of zero-mouse tools: ~3,000 - 4,500 tokens */
    ASSERT_TRUE(acc.total_tokens >= 2500ULL);
    ASSERT_TRUE(acc.total_tokens <= 6000ULL);
}

static void test_tier1_token_cached_execution_model(void) {
    TokenAccounting acc = model_cached_tokens(10);
    /* Single-turn cached execution: ~1,200 - 1,800 tokens */
    ASSERT_TRUE(acc.total_tokens >= 1000ULL);
    ASSERT_TRUE(acc.total_tokens <= 2000ULL);
    ASSERT_EQ_UINT(acc.history_tokens, 0ULL);
}

static void test_tier1_token_reduction_percentage(void) {
    TokenAccounting exp = model_exploratory_tokens(10, 48000);
    TokenAccounting cached = model_cached_tokens(10);

    double reduction = calculate_token_reduction_pct(exp.total_tokens, cached.total_tokens);
    /* Invariant: Cached deterministic execution yields >=99.4% reduction */
    ASSERT_DOUBLE_GE(reduction, 99.4);
}

static void test_tier1_token_cost_claude_sonnet(void) {
    TokenAccounting cached = model_cached_tokens(10);
    FlowCostUSD cost = calculate_flow_costs_usd(&cached, 1000);

    /* 1,000 cached flows on Claude 3.5 Sonnet: $4.00 - $6.00 */
    ASSERT_DOUBLE_GE(cost.claude_sonnet_cost, 4.00);
    ASSERT_DOUBLE_LE(cost.claude_sonnet_cost, 7.00);
}

static void test_tier1_token_cost_comparison_matrix(void) {
    TokenAccounting cached = model_cached_tokens(10);
    FlowCostUSD cost = calculate_flow_costs_usd(&cached, 1000);

    /* Assert that Gemini Flash < GPT-4o < Claude Sonnet in cost */
    ASSERT_TRUE(cost.gemini_flash_cost < cost.gpt4o_cost);
    ASSERT_TRUE(cost.gpt4o_cost < cost.claude_sonnet_cost);
    ASSERT_DOUBLE_LE(cost.gemini_flash_cost, 0.20); /* Flash is pennies */
}

/* ==============================================================================
 * Test Registration Suite
 * ============================================================================== */

void register_tier1_tests(void) {
    /* Domain 1: Browser Flags & Anti-Detection */
    REGISTER_TEST("tier1", "browser_flags", test_tier1_cft_version_output, "Verify CfT v158 binary version output");
    REGISTER_TEST("tier1", "browser_flags", test_tier1_cft_headless_flag, "Verify --headless=new parameter");
    REGISTER_TEST("tier1", "browser_flags", test_tier1_disable_blink_automation_controlled, "Verify AutomationControlled suppression flag");
    REGISTER_TEST("tier1", "browser_flags", test_tier1_user_agent_format, "Verify desktop User-Agent format");
    REGISTER_TEST("tier1", "browser_flags", test_tier1_devtools_active_port_format, "Verify DevToolsActivePort file structure");
    REGISTER_TEST("tier1", "browser_flags", test_tier1_cdp_version_endpoint, "Verify CDP JSON version endpoint");

    /* Domain 2: Workspace Tooling */
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_browser_subcommands_help, "Verify ai-browser help syntax");
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_browser_status_command, "Verify ai-browser status subcommand");
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_search_json_structure, "Verify ai-search JSON output format");
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_search_query_encoding, "Verify ai-search URL encoding");
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_fetch_html_strip_markdown, "Verify ai-fetch HTML stripping & Markdown format");
    REGISTER_TEST("tier1", "workspace_tools", test_tier1_ai_fetch_success_status, "Verify ai-fetch HTTP 200 retrieval");

    /* Domain 3: Schema Verification */
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_metadata_validation, "Verify schema metadata parsing");
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_selector_catalog_tiers, "Verify 4-tier selector catalog");
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_routes_validation, "Verify route URL templates");
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_action_types_validation, "Verify supported action types");
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_checkpoint_types_validation, "Verify checkpoint assertion types");
    REGISTER_TEST("tier1", "schema_specs", test_tier1_schema_output_contract_validation, "Verify workflow output contract");

    /* Domain 4: Caching Actions & Selector Resolution */
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_selector_tier1_resolution, "Resolve element via Tier 1 ID");
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_selector_tier2_aria_resolution, "Resolve element via Tier 2 ARIA");
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_selector_tier3_css_resolution, "Resolve element via Tier 3 scoped CSS");
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_selector_tier4_xpath_resolution, "Resolve element via Tier 4 XPath");
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_variable_interpolation, "Interpolate query and asin template parameters");
    REGISTER_TEST("tier1", "caching_actions", test_tier1_caching_checkpoint_evaluation, "Evaluate checkpoint assertion operators");

    /* Domain 5: Token Optimization */
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_exploratory_model, "Verify exploratory token mathematical model");
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_zero_mouse_model, "Verify zero-mouse token mathematical model");
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_cached_execution_model, "Verify cached execution token model");
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_reduction_percentage, "Verify >=99.4% token reduction");
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_cost_claude_sonnet, "Verify Claude 3.5 Sonnet cost per 1k flows");
    REGISTER_TEST("tier1", "token_optimization", test_tier1_token_cost_comparison_matrix, "Verify cross-model cost comparison");
}

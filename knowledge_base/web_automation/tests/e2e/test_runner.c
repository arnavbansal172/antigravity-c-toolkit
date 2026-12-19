#include "e2e_test.h"
#include <string.h>
#include <strings.h>
#include <time.h>

TestRegistry g_test_registry;

void test_registry_init(bool verbose) {
    memset(&g_test_registry, 0, sizeof(g_test_registry));
    g_test_registry.verbose = verbose;
}

void test_register(const char *name, const char *tier, const char *domain, const char *desc, void (*fn)(void)) {
    if (g_test_registry.count >= 256) {
        fprintf(stderr, "Error: Maximum test count (256) exceeded.\n");
        return;
    }
    TestCase *tc = &g_test_registry.tests[g_test_registry.count++];
    tc->name = name;
    tc->tier = tier;
    tc->domain = domain;
    tc->description = desc;
    tc->fn = fn;
    tc->passed = false;
    tc->duration_ms = 0.0;
    tc->error_msg[0] = '\0';
}

bool test_run_single(TestCase *tc) {
    if (!tc || !tc->fn) return false;

    g_test_registry.current_failed = false;
    g_test_registry.current_error[0] = '\0';

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    tc->fn();

    clock_gettime(CLOCK_MONOTONIC, &end);
    tc->duration_ms = ((double)(end.tv_sec - start.tv_sec) * 1000.0) +
                      ((double)(end.tv_nsec - start.tv_nsec) / 1000000.0);

    if (!g_test_registry.current_failed) {
        tc->passed = true;
        tc->error_msg[0] = '\0';
        g_test_registry.passed_count++;
        printf("  " COLOR_GREEN "[PASS]" COLOR_RESET " %-60s (%6.2f ms) - %s\n",
               tc->name, tc->duration_ms, tc->description);
    } else {
        tc->passed = false;
        snprintf(tc->error_msg, sizeof(tc->error_msg), "%s", g_test_registry.current_error);
        g_test_registry.failed_count++;
        printf("  " COLOR_RED "[FAIL]" COLOR_RESET " %-60s (%6.2f ms) - %s\n",
               tc->name, tc->duration_ms, tc->description);
        printf("         " COLOR_RED "Error: %s" COLOR_RESET "\n", tc->error_msg);
    }

    return tc->passed;
}

void test_run_all(const char *tier_filter, const char *name_pattern) {
    g_test_registry.passed_count = 0;
    g_test_registry.failed_count = 0;

    const char *current_tier = NULL;

    for (size_t i = 0; i < g_test_registry.count; i++) {
        TestCase *tc = &g_test_registry.tests[i];

        if (tier_filter && strlen(tier_filter) > 0) {
            if (strcasecmp(tc->tier, tier_filter) != 0) {
                continue;
            }
        }

        if (name_pattern && strlen(name_pattern) > 0) {
            if (strstr(tc->name, name_pattern) == NULL && strstr(tc->description, name_pattern) == NULL) {
                continue;
            }
        }

        if (!current_tier || strcmp(current_tier, tc->tier) != 0) {
            current_tier = tc->tier;
            printf("\n" COLOR_BOLD COLOR_CYAN "=== Running Test Suite: %s ===" COLOR_RESET "\n", current_tier);
        }

        test_run_single(tc);
    }
}

void test_print_summary(void) {
    size_t total = g_test_registry.passed_count + g_test_registry.failed_count;
    double pass_rate = total > 0 ? ((double)g_test_registry.passed_count / (double)total) * 100.0 : 0.0;

    /* Tiers breakdown */
    size_t t1_total = 0, t1_pass = 0;
    size_t t2_total = 0, t2_pass = 0;
    size_t t3_total = 0, t3_pass = 0;
    size_t t4_total = 0, t4_pass = 0;
    double total_ms = 0.0;

    for (size_t i = 0; i < g_test_registry.count; i++) {
        TestCase *tc = &g_test_registry.tests[i];
        if (!tc->passed && tc->error_msg[0] == '\0') continue; /* not executed */
        total_ms += tc->duration_ms;
        if (strcmp(tc->tier, "tier1") == 0) {
            t1_total++;
            if (tc->passed) t1_pass++;
        } else if (strcmp(tc->tier, "tier2") == 0) {
            t2_total++;
            if (tc->passed) t2_pass++;
        } else if (strcmp(tc->tier, "tier3") == 0) {
            t3_total++;
            if (tc->passed) t3_pass++;
        } else if (strcmp(tc->tier, "tier4") == 0) {
            t4_total++;
            if (tc->passed) t4_pass++;
        }
    }

    printf("\n" COLOR_BOLD "================================================================================" COLOR_RESET "\n");
    printf(COLOR_BOLD "                     Web Automation E2E Test Execution Summary" COLOR_RESET "\n");
    printf(COLOR_BOLD "================================================================================" COLOR_RESET "\n");
    if (t1_total > 0)
        printf("  Tier 1 (Feature Coverage):        %2zu / %2zu passed (%5.1f%%)\n",
               t1_pass, t1_total, (double)t1_pass * 100.0 / (double)t1_total);
    if (t2_total > 0)
        printf("  Tier 2 (Boundary & Edges):        %2zu / %2zu passed (%5.1f%%)\n",
               t2_pass, t2_total, (double)t2_pass * 100.0 / (double)t2_total);
    if (t3_total > 0)
        printf("  Tier 3 (Pairwise Combinations):   %2zu / %2zu passed (%5.1f%%)\n",
               t3_pass, t3_total, (double)t3_pass * 100.0 / (double)t3_total);
    if (t4_total > 0)
        printf("  Tier 4 (Enterprise Scenarios):    %2zu / %2zu passed (%5.1f%%)\n",
               t4_pass, t4_total, (double)t4_pass * 100.0 / (double)t4_total);

    printf("--------------------------------------------------------------------------------\n");
    printf("  Total Executed:                   %zu\n", total);
    if (g_test_registry.failed_count == 0) {
        printf("  Total Passed:                     " COLOR_GREEN COLOR_BOLD "%zu (%.1f%%)" COLOR_RESET "\n",
               g_test_registry.passed_count, pass_rate);
        printf("  Total Failed:                     " COLOR_GREEN "0" COLOR_RESET "\n");
    } else {
        printf("  Total Passed:                     %zu (%.1f%%)\n", g_test_registry.passed_count, pass_rate);
        printf("  Total Failed:                     " COLOR_RED COLOR_BOLD "%zu" COLOR_RESET "\n",
               g_test_registry.failed_count);
    }
    printf("  Total Duration:                   %.2f ms\n", total_ms);
    printf(COLOR_BOLD "================================================================================" COLOR_RESET "\n");
}

static void escape_json_str(const char *in, char *out, size_t out_size) {
    if (!in || !out || out_size == 0) return;
    size_t o = 0;
    for (size_t i = 0; in[i] != '\0' && o + 2 < out_size; i++) {
        if (in[i] == '\"' || in[i] == '\\') {
            out[o++] = '\\';
            out[o++] = in[i];
        } else if (in[i] == '\n') {
            out[o++] = '\\';
            out[o++] = 'n';
        } else if (in[i] == '\r') {
            out[o++] = '\\';
            out[o++] = 'r';
        } else if (in[i] == '\t') {
            out[o++] = '\\';
            out[o++] = 't';
        } else {
            out[o++] = in[i];
        }
    }
    out[o] = '\0';
}

void test_export_json(const char *json_path) {
    if (!json_path) return;
    FILE *f = fopen(json_path, "w");
    if (!f) {
        fprintf(stderr, "Error opening JSON output file: %s\n", json_path);
        return;
    }

    size_t total = g_test_registry.passed_count + g_test_registry.failed_count;
    double pass_rate = total > 0 ? ((double)g_test_registry.passed_count / (double)total) * 100.0 : 0.0;
    double total_ms = 0.0;

    size_t t1_total = 0, t1_pass = 0;
    size_t t2_total = 0, t2_pass = 0;
    size_t t3_total = 0, t3_pass = 0;
    size_t t4_total = 0, t4_pass = 0;

    for (size_t i = 0; i < g_test_registry.count; i++) {
        TestCase *tc = &g_test_registry.tests[i];
        if (!tc->passed && tc->error_msg[0] == '\0') continue;
        total_ms += tc->duration_ms;
        if (strcmp(tc->tier, "tier1") == 0) {
            t1_total++;
            if (tc->passed) t1_pass++;
        } else if (strcmp(tc->tier, "tier2") == 0) {
            t2_total++;
            if (tc->passed) t2_pass++;
        } else if (strcmp(tc->tier, "tier3") == 0) {
            t3_total++;
            if (tc->passed) t3_pass++;
        } else if (strcmp(tc->tier, "tier4") == 0) {
            t4_total++;
            if (tc->passed) t4_pass++;
        }
    }

    time_t now = time(NULL);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%dT%H:%M:%SZ", gmtime(&now));

    fprintf(f, "{\n");
    fprintf(f, "  \"timestamp\": \"%s\",\n", time_str);
    fprintf(f, "  \"total_executed\": %zu,\n", total);
    fprintf(f, "  \"total_passed\": %zu,\n", g_test_registry.passed_count);
    fprintf(f, "  \"total_failed\": %zu,\n", g_test_registry.failed_count);
    fprintf(f, "  \"pass_rate_pct\": %.2f,\n", pass_rate);
    fprintf(f, "  \"total_duration_ms\": %.2f,\n", total_ms);
    fprintf(f, "  \"tier_summary\": {\n");
    fprintf(f, "    \"tier1\": { \"total\": %zu, \"passed\": %zu, \"failed\": %zu },\n",
            t1_total, t1_pass, t1_total - t1_pass);
    fprintf(f, "    \"tier2\": { \"total\": %zu, \"passed\": %zu, \"failed\": %zu },\n",
            t2_total, t2_pass, t2_total - t2_pass);
    fprintf(f, "    \"tier3\": { \"total\": %zu, \"passed\": %zu, \"failed\": %zu },\n",
            t3_total, t3_pass, t3_total - t3_pass);
    fprintf(f, "    \"tier4\": { \"total\": %zu, \"passed\": %zu, \"failed\": %zu }\n",
            t4_total, t4_pass, t4_total - t4_pass);
    fprintf(f, "  },\n");
    fprintf(f, "  \"tests\": [\n");

    bool first = true;
    for (size_t i = 0; i < g_test_registry.count; i++) {
        TestCase *tc = &g_test_registry.tests[i];
        if (!tc->passed && tc->error_msg[0] == '\0') continue;

        if (!first) fprintf(f, ",\n");
        first = false;

        char esc_desc[512] = {0};
        char esc_err[1024] = {0};
        escape_json_str(tc->description, esc_desc, sizeof(esc_desc));
        escape_json_str(tc->error_msg, esc_err, sizeof(esc_err));

        fprintf(f, "    {\n");
        fprintf(f, "      \"name\": \"%s\",\n", tc->name);
        fprintf(f, "      \"tier\": \"%s\",\n", tc->tier);
        fprintf(f, "      \"domain\": \"%s\",\n", tc->domain);
        fprintf(f, "      \"description\": \"%s\",\n", esc_desc);
        fprintf(f, "      \"passed\": %s,\n", tc->passed ? "true" : "false");
        fprintf(f, "      \"duration_ms\": %.2f,\n", tc->duration_ms);
        fprintf(f, "      \"error\": \"%s\"\n", esc_err);
        fprintf(f, "    }");
    }
    fprintf(f, "\n  ]\n");
    fprintf(f, "}\n");

    fclose(f);
    printf("Exported test results to JSON: %s\n", json_path);
}

static void print_usage(const char *prog) {
    printf("Usage: %s [OPTIONS]\n\n", prog);
    printf("Options:\n");
    printf("  --all              Execute all test tiers (Tiers 1-4) [Default]\n");
    printf("  --tier <1|2|3|4>   Execute specified tier only\n");
    printf("  --tier1            Execute Tier 1 Feature Coverage tests\n");
    printf("  --tier2            Execute Tier 2 Boundary & Edge tests\n");
    printf("  --tier3            Execute Tier 3 Pairwise Combination tests\n");
    printf("  --tier4            Execute Tier 4 Enterprise Scenario tests\n");
    printf("  --filter <str>     Filter tests matching substring <str>\n");
    printf("  --json <path>      Export structured results to JSON file\n");
    printf("  --verbose          Enable verbose debug outputs\n");
    printf("  --help, -h         Display this help message\n");
}

int main(int argc, char **argv) {
    const char *tier_filter = NULL;
    const char *name_pattern = NULL;
    const char *json_path = NULL;
    bool verbose = false;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--all") == 0) {
            tier_filter = NULL;
        } else if (strcmp(argv[i], "--tier1") == 0) {
            tier_filter = "tier1";
        } else if (strcmp(argv[i], "--tier2") == 0) {
            tier_filter = "tier2";
        } else if (strcmp(argv[i], "--tier3") == 0) {
            tier_filter = "tier3";
        } else if (strcmp(argv[i], "--tier4") == 0) {
            tier_filter = "tier4";
        } else if (strcmp(argv[i], "--tier") == 0 && i + 1 < argc) {
            int t = atoi(argv[++i]);
            if (t == 1) tier_filter = "tier1";
            else if (t == 2) tier_filter = "tier2";
            else if (t == 3) tier_filter = "tier3";
            else if (t == 4) tier_filter = "tier4";
        } else if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc) {
            name_pattern = argv[++i];
        } else if (strcmp(argv[i], "--json") == 0 && i + 1 < argc) {
            json_path = argv[++i];
        } else if (strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    test_registry_init(verbose);

    /* Register All Test Tiers */
    register_tier1_tests();
    register_tier2_tests();
    register_tier3_tests();
    register_tier4_tests();

    /* Execute Selected Tests */
    test_run_all(tier_filter, name_pattern);

    /* Summary & Reporting */
    test_print_summary();

    if (json_path) {
        test_export_json(json_path);
    }

    return (g_test_registry.failed_count == 0) ? 0 : 1;
}

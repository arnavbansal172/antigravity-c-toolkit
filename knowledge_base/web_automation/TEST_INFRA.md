# Web Automation End-to-End Test Infrastructure Specification (TEST_INFRA.md)

**Document Version**: 1.0.0  
**Target Environment**: Linux x86_64, 11th Gen Intel Core i3-1125G4 (Tiger Lake AVX2/AVX-512)  
**Security Mode**: Pure C11 Hardened Systems Architecture (`-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3 -fPIE -pie`)  
**Scope**: Track B Independent Opaque-Box E2E Testing Track for Web Automation, Interaction Caching, and Token Optimization  

---

## 1. Executive Summary & Dual Track Architecture

This document specifies the testing philosophy, methodology, architectural taxonomy, feature mapping, execution interfaces, and statutory quality thresholds for the **Web Automation and Deterministic Interaction Caching Module** (`/home/randombro/knowledge_base/web_automation/`).

In accordance with `PROJECT.md` and the workspace mandate in `/home/randombro/GEMINI.md`, engineering is partitioned into two concurrent, decoupled tracks:
- **Track A (Implementation Track)**: Implements M1 (Research & Anti-Bot Report), M2 (Interaction Caching Schema & Workflows), M3 (Token Optimization & Cost Models), M4 (Pure C11 Interaction Cache Engine & Hardening), and M5 (Adversarial Hardening).
- **Track B (E2E Testing Track)**: Operates with complete structural independence to design, build, and execute a comprehensive opaque-box test suite across Tiers 1 through 4, culminating in the publication of `TEST_READY.md`.

```
===================================================================================================
                               WEB AUTOMATION KNOWLEDGE BASE ROOT
                          /home/randombro/knowledge_base/web_automation/
===================================================================================================
                                  │                               │
                                  ▼                               ▼
                 [Track A: Implementation Track]     [Track B: E2E Testing Track]
                 ├── M1: Methodology & Anti-Bot      ├── Tier 1: Feature Coverage (Isolation)
                 ├── M2: Caching Schema & Workflows  ├── Tier 2: Boundary & Corner Cases
                 ├── M3: Token Optimization Models   ├── Tier 3: Cross-Feature Interactions
                 ├── M4: Systems C Engine Hardening  ├── Tier 4: Real-World Scenarios
                 └── M5: Final Pass & Tier 5 Hardening └── Publishes TEST_READY.md
===================================================================================================
```

### 1.1 Testing Philosophy: Opaque-Box Invariance
The E2E test framework strictly adheres to requirement-driven, opaque-box testing:
1. **Observable Contract Invariance**: Tests interface exclusively with public contracts, standard CLI arguments, standard files, HTTP/CDP endpoints, and structured JSON/YAML schemas. No test inspects private static variables or relies on implementation internals.
2. **Deterministic Output Derivation**: For every assertion, an authoritative derivation source exists (e.g., standard CLI outputs, RFC specifications, mathematical token equations, ext4 persistence guarantees).
3. **Zero-Placeholder Guarantee**: In accordance with `GEMINI.md`, all tests, fixtures, and assertion routines are genuine, compilable, and fully implemented. No test contains `// TODO`, unwritten stubs, or trivial `assert(1 == 1)` facades.
4. **Self-Contained Isolation**: Every test sets up its own state, allocates memory from dedicated arenas or stack frames, executes independently of test execution order, and cleans up temporary filesystem artifacts upon completion.

---

## 2. Formal Testing Methodologies

The test suite applies four rigorous, formal testing methodologies to achieve exhaustive coverage across the web automation stack:

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                                FORMAL TEST METHODOLOGIES                                │
├───────────────────────────────┬───────────────────────────────┬────────────────────────┤
│ 1. Category-Partition         │ 2. Boundary Value Analysis    │ 3. Combinatorial /     │
│    Systematic partitioning of │    Stress testing of limits,  │    Pairwise Testing    │
│    inputs into discrete equivalence│ cutoffs, truncation, and │    2-way parameter     │
│    classes and fault categories.   │ resource ceilings.       │    interaction checks. │
├───────────────────────────────┴───────────────────────────────┴────────────────────────┤
│ 4. Real-World Workload Modeling                                                        │
│    Full lifecycle e-commerce workflows (Search -> PDP -> Add to Cart -> Cart Subtotal  │
│    Verification -> Golden Boundary Safety Halt).                                       │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

### 2.1 Category-Partition Method
The input domain of every tool, parser, and caching engine is systematically decomposed into functional categories and equivalence partitions:
- **CLI Invocations**:
  - `ai-browser`: Valid subcommands (`start`, `headful`, `status`, `stop`), invalid commands, missing arguments, extraneous flags.
  - `ai-search`: Valid search queries, multi-word queries, URL-encoded special characters, empty queries, whitespace queries.
  - `ai-fetch`: Valid HTTP/HTTPS URLs, 404 targets, non-existent DNS domains, redirected URLs (1 to 5 hops), redirect loops (>5 hops), empty arguments.
- **Web Action Schemas**:
  - Schema Metadata: Valid schema versions, target domains, anti-bot tiers (`low`, `medium`, `high`, `hardened`), viewport definitions.
  - Selector Catalog: 4-tier selector hierarchies (Tier 1: Data Attributes/IDs, Tier 2: ARIA/Accessibility, Tier 3: Scoped CSS, Tier 4: XPath).
  - Action Nodes: `navigate`, `click`, `fill`, `evaluate`, `dismiss_optional_modal`, `halt_at_safety_gate`.
  - Checkpoint Assertions: `assert_url_contains`, `assert_element_exists`, `assert_array_min_length`, `assert_equals`, `assert_not_null`.

### 2.2 Boundary Value Analysis (BVA)
Boundary conditions represent the primary source of software faults. BVA tests the three canonical points for every numeric, length, or resource boundary: **just inside ($N-1$)**, **on boundary ($N$)**, and **just outside ($N+1$)**:
- **Character Truncation Boundary (8,000 chars in `ai-fetch`)**:
  - Point A ($N-1$): 7,999 characters (un-truncated, 100% preserved).
  - Point B ($N$): Exactly 8,000 characters (exact limit, zero bytes clipped).
  - Point C ($N+1$): 8,001 characters (strictly truncated to 8,000 characters).
  - Stress Point: 100,000 characters (massive HTML payload safely sliced without buffer overflow).
- **Filesystem & Persistence Boundaries**:
  - 0-byte write attempts (rejected or handled cleanly).
  - Sibling temporary file atomic swap (`target.tmp.XXXXXX` -> `target`).
  - Ext4 directory fsync ordering.
  - CRC-32 checksum corruption in Write-Ahead Log records.
- **Memory Boundaries**:
  - Monotonic arena pre-allocation limit (allocations up to capacity succeed; allocations exceeding capacity fail cleanly with `NULL`).
  - Length-prefixed `ByteSlice` sub-slicing within bounds vs out-of-bounds.

### 2.3 Combinatorial & Pairwise Testing
Pairwise testing systematically tests combinations of orthogonal feature dimensions to uncover cross-feature interaction bugs:
1. **Zero-Mouse Truncation $\times$ Headless Browser Caching Fallback**:
   When `ai-fetch` truncates large pages at 8,000 chars (losing technical specs tables), the system detects truncation and falls back to cached headless browser CDP extraction.
2. **Dual MCP Server $\times$ Anti-Detection Flags**:
   Verifying that invoking Chrome via `--autoConnect` to `ai-browser` inherits `--disable-blink-features=AutomationControlled` (`webdriver=false`), whereas vanilla MCP launches leak `webdriver=true`.
3. **Monotonic Arena Memory $\times$ Web Action Schema AST Parsing**:
   Validating that parsing complete multi-step JSON/YAML workflows executes strictly within a 64KB monotonic `Arena` without dynamic heap allocation.
4. **Cascading Selectors $\times$ Deterministic Checkpoints**:
   Testing Tier 2 ARIA fallback selector resolution in tandem with checkpoint verification (`assert_element_exists` + `assert_url_contains`).
5. **Token Accounting Model $\times$ Execution Path Routing**:
   Verifying that query classification correctly routes read-only queries to Tier 0 (`ai-search`) and interactive flows to Tier 1 (Cached Actions) within strict token budgets.
6. **Atomic Persistence $\times$ Workflow AST Serialization**:
   Serializing an in-memory workflow cache to disk using crash-resilient atomic write-rename and verifying byte-for-byte readback fidelity.

### 2.4 Real-World Workload Modeling
Simulates authentic human e-commerce workflows without simulated shortcuts:
- **Search Formulation**: Direct URL template substitution (`/s?k=logitech+wireless+mouse`).
- **Catalog Card Extraction**: Extracting 16+ result cards, identifying sponsored advertisements (`puis-sponsored-label-text`), and isolating the top organic item (`ASIN: B0D18192T2`).
- **Canonical PDP Resolution**: Normalizing tracking URLs to canonical `/dp/{asin}` format.
- **Full Specifications Extraction**: Parsing 26-row technical specifications tables (`#productDetails_techSpec_section_1 tr`).
- **Add-to-Cart Trigger**: Clicking primary buy-box `#add-to-cart-button`.
- **Interstitial Popover Dismissal**: Detecting and dismissing warranty upsells (`#attachSiNoCoverage`).
- **Cart Audit & Mathematical Verification**: Verifying line-item ASIN match, extracting subtotal, and validating that $\sum (\text{item\_price} \times \text{qty}) == \text{subtotal}$.
- **Golden Boundary Safety Halt**: Detecting `input[name="proceedToRetailCheckout"]` and executing a mandatory stop before payment credentials or transactions can be initiated.

---

## 3. Feature Inventory & Verification Mapping

All 27 features inventoried in `PROJECT.md` are directly mapped to specific test tiers, test suites, and expected derivations:

| Feature # | Feature Name | Test Tier | Test Function(s) | Expected Output Derivation Source |
|:---:|:---|:---:|:---|:---|
| 1 | Chrome for Testing Configuration & Flag Audit | Tier 1 | `test_tier1_cft_version_output`, `test_tier1_cft_headless_flag` | `/home/randombro/.local/bin/google-chrome --version`, `ai-browser:27-38` |
| 2 | Anti-Detection & AutomationControlled Evaluation | Tier 1 | `test_tier1_disable_blink_automation_controlled`, `test_tier1_user_agent_format` | `ai-browser:30-31`, CDP `/json/version` endpoint |
| 3 | Dual MCP Server Architecture & Binding Analysis | Tier 1, 3 | `test_tier1_devtools_active_port_format`, `test_tier3_dual_mcp_autoconnect_vs_cft_flags` | `~/.config/google-chrome/DevToolsActivePort`, `mcp_config.json` |
| 4 | Modern Anti-Bot Systems Comparative Benchmark | Tier 1 | `test_tier1_anti_bot_benchmark_signatures` | `explorer_survey_browser/handoff.md` § 1.4 |
| 5 | CDP Protocol Leak Analysis | Tier 1 | `test_tier1_cdp_version_endpoint`, `test_tier1_cdp_runtime_leak_signature` | Rebrowser Bot Detector findings, CDP 1.3 spec |
| 6 | GPU Rasterizer & WebGL SwiftShader Leak Analysis | Tier 1 | `test_tier1_webgl_swiftshader_signature` | Sannysoft benchmark telemetry (`0x0000C0DE`) |
| 7 | User-Agent & Client Hints Version Alignment | Tier 1 | `test_tier1_ua_client_hints_discrepancy` | Chrome 133 vs CfT 158 HTTP header audit |
| 8 | Global Knowledge Base Alignment & Governance | Tier 1 | `test_tier1_kb_governance_layout` | `knowledge_base/README.md` § 4-Stage Pipeline |
| 9 | Architecture Documentation & Remediation Blueprint | Tier 1 | `test_tier1_architecture_blueprint_contracts` | `PROJECT.md` § Architecture & Layout |
| 10 | Interaction Caching Schema Definition | Tier 1, 2 | `test_tier1_schema_metadata_validation`, `test_tier2_schema_empty_string_rejection` | `schemas/web_action_schema.json` specification |
| 11 | Multi-Tiered Selector Cascading Fallback Hierarchy | Tier 1, 2 | `test_tier1_caching_selector_tier1_resolution`, `test_tier2_selector_fallback_*` | 4-tier selector hierarchy (ID -> ARIA -> CSS -> XPath) |
| 12 | Deterministic Navigation & State Checkpoints | Tier 1, 2 | `test_tier1_schema_checkpoint_types_validation`, `test_tier2_checkpoint_assertion_mismatch` | Checkpoint contracts (`assert_url_contains`, etc.) |
| 13 | Production E-Commerce Search & Catalog Workflow | Tier 4 | `test_tier4_scenario_catalog_search_sponsored_filter` | Live Amazon catalog DOM structure (`amazon.in`) |
| 14 | Canonical PDP Resolution & Specs Extraction | Tier 4 | `test_tier4_scenario_canonical_pdp_resolution_specs` | Canonical `/dp/{asin}` routing, 26-row specs |
| 15 | Add-to-Cart Action & Interstitial Handling | Tier 4 | `test_tier4_scenario_add_to_cart_interstitial_handling` | `#add-to-cart-button`, `#attachSiNoCoverage` dismissal |
| 16 | Cart Audit, Math Validation & Safety Gate | Tier 4 | `test_tier4_scenario_cart_audit_subtotal_math`, `test_tier4_scenario_golden_boundary_safety_halt` | Cart view DOM, subtotal equality $\sum (P \times Q) == Subtotal$ |
| 17 | Quantitative Token Consumption Models | Tier 1 | `test_tier1_token_exploratory_model`, `test_tier1_token_cached_execution_model` | Mathematical token model $T = \sum (P + R + H + C)$ |
| 18 | Zero-Mouse Tooling Evaluation | Tier 1, 2 | `test_tier1_ai_search_json_structure`, `test_tier2_ai_fetch_8000_char_boundary_*` | `ai-search` and `ai-fetch` runtime behavior |
| 19 | Cost & Latency Benchmark Across LLM Tiers | Tier 1 | `test_tier1_token_cost_claude_sonnet`, `test_tier1_token_cost_comparison_matrix` | Pricing matrices for Sonnet ($3/15), GPT-4o ($2.5/10) |
| 20 | Token Minimization Enforcement Guidelines | Tier 3 | `test_tier3_token_accounting_with_execution_routing` | 4-Tier token hierarchy (Tier 0 -> Tier 1 -> Tier 3) |
| 21 | Battery-less Mains Power Crash Resilience | Tier 2, 3 | `test_tier2_atomic_write_rename_*`, `test_tier3_atomic_persistence_with_workflow_cache` | `/sys/class/power_supply/ACAD`, `atomic_write_rename` |
| 22 | Zero-Heap Arena Memory Model for Cache Engine | Tier 2, 3 | `test_tier2_arena_capacity_exhaustion`, `test_tier3_arena_memory_with_schema_parsing` | `sys_core.h` monotonic `Arena` & `ByteSlice` |
| 23 | Pure C11 Interaction Cache Engine & Validator | Tier 1, 3 | `test_tier1_schema_action_types_validation`, `test_tier3_arena_memory_with_schema_parsing` | `include/web_cache.h`, pure C11 zero-heap parser |
| 24 | Hardened C Toolchain & Static Analysis | Harness | `Makefile` build gate, compiler flags | `-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3 -fPIE -pie` |
| 25 | Dongle Modem Safety & Hardware Guard Compliance | Tier 2 | `test_tier2_dongle_safety_check` | MTD partition write prohibition, AT commands |
| 26 | E2E Test Suite Execution (Tiers 1-4 100% Pass) | Runner | `test_runner.c`, `e2e_test_runner` binary | 100% pass rate requirement across all tiers |
| 27 | Tier 5 Adversarial Coverage Hardening | M5 Gate | Verified in Track A M5 milestone | Adversarial stress, memory corruption, fault injection |

---

## 4. 4-Tier Test Architecture & Matrix

The test harness comprises **72 distinct, self-contained test cases** across four tiers:

```
┌───────────────────────────────────────────────────────────────────────────────────┐
│                           E2E TEST HARNESS ARCHITECTURE                           │
├─────────────────────┬─────────────────────┬───────────────────┬───────────────────┤
│ Tier 1: Isolation   │ Tier 2: Boundary    │ Tier 3: Pairwise  │ Tier 4: Scenarios │
│ 30 Test Cases       │ 30 Test Cases       │ 6 Test Cases      │ 6 Test Cases      │
│ (>=5 per feature)   │ (>=5 per feature)   │ (Cross-feature)   │ (Real E-Commerce) │
└─────────────────────┴─────────────────────┴───────────────────┴───────────────────┘
```

### 4.1 Tier 1: Feature Coverage (Isolation)
Exercises happy paths in strict isolation. Divided into 5 distinct domains (6 tests each = 30 tests):
1. **Browser Flags & Anti-Detection**:
   - `test_tier1_cft_version_output`: Confirms Google Chrome for Testing v158 binary version.
   - `test_tier1_cft_headless_flag`: Validates `--headless=new` parameter in launch script.
   - `test_tier1_disable_blink_automation_controlled`: Validates `--disable-blink-features=AutomationControlled` parameter.
   - `test_tier1_user_agent_format`: Validates Chrome 133 emulation User-Agent string syntax.
   - `test_tier1_devtools_active_port_format`: Validates port and DevTools GUID in `DevToolsActivePort`.
   - `test_tier1_cdp_version_endpoint`: Validates CDP JSON endpoint properties.
2. **Workspace Tooling Checks**:
   - `test_tier1_ai_browser_subcommands_help`: Validates `ai-browser` syntax output.
   - `test_tier1_ai_browser_status_command`: Validates status detection of active instance.
   - `test_tier1_ai_search_json_structure`: Validates structured JSON schema from `ai-search`.
   - `test_tier1_ai_search_query_encoding`: Validates URL encoding of special characters in search queries.
   - `test_tier1_ai_fetch_html_strip_markdown`: Validates HTML-to-markdown stripping and heading conversion.
   - `test_tier1_ai_fetch_success_status`: Validates successful HTTP 200 payload retrieval.
3. **Schema Specification Verification**:
   - `test_tier1_schema_metadata_validation`: Validates domain, version, and viewport parameters.
   - `test_tier1_schema_selector_catalog_tiers`: Validates 4-tier selector catalog hierarchy.
   - `test_tier1_schema_routes_validation`: Validates search, canonical PDP, and cart URL templates.
   - `test_tier1_schema_action_types_validation`: Validates support for all 6 action node primitives.
   - `test_tier1_schema_checkpoint_types_validation`: Validates state assertion operators.
   - `test_tier1_schema_output_contract_validation`: Validates structured output result definitions.
4. **Caching Actions & Selector Resolution**:
   - `test_tier1_caching_selector_tier1_resolution`: Tests element resolution via Tier 1 ID/attribute.
   - `test_tier1_caching_selector_tier2_aria_resolution`: Tests element resolution via Tier 2 ARIA label.
   - `test_tier1_caching_selector_tier3_css_resolution`: Tests element resolution via Tier 3 scoped CSS.
   - `test_tier1_caching_selector_tier4_xpath_resolution`: Tests element resolution via Tier 4 XPath.
   - `test_tier1_caching_variable_interpolation`: Tests mustache parameter substitution (`{{asin}}`).
   - `test_tier1_caching_checkpoint_evaluation`: Tests assertion pass logic on matching state.
5. **Token Optimization Equations & Accounting**:
   - `test_tier1_token_exploratory_model`: Verifies exploratory multi-turn formula ($250k-400k tokens).
   - `test_tier1_token_zero_mouse_model`: Verifies direct zero-mouse formula ($3k-4.5k tokens).
   - `test_tier1_token_cached_execution_model`: Verifies cached deterministic formula ($1.2k-1.8k tokens).
   - `test_tier1_token_reduction_percentage`: Computes and verifies >=99.4% token reduction.
   - `test_tier1_token_cost_claude_sonnet`: Verifies cost per 1,000 flows on Claude 3.5 Sonnet ($4-$6).
   - `test_tier1_token_cost_comparison_matrix`: Verifies cross-model cost comparison (Sonnet, GPT-4o, Flash).

### 4.2 Tier 2: Boundary & Corner Cases
Stresses edges, cutoffs, failures, and corruptions. Divided into 5 areas (6 tests each = 30 tests):
1. **Empty & Malformed Arguments**:
   - `test_tier2_ai_search_empty_arg`: Asserts exit code 1 and usage error on empty query.
   - `test_tier2_ai_search_whitespace_arg`: Asserts proper rejection of whitespace query.
   - `test_tier2_ai_fetch_empty_arg`: Asserts exit code 1 and usage error on empty URL.
   - `test_tier2_ai_fetch_malformed_url`: Asserts clean failure on invalid URL protocol scheme.
   - `test_tier2_ai_browser_invalid_subcommand`: Asserts exit code 1 on unrecognized subcommand.
   - `test_tier2_schema_empty_string_rejection`: Asserts parser rejection of 0-byte or empty schema string.
2. **Network & HTTP Error Handlings**:
   - `test_tier2_ai_fetch_404_error`: Asserts exit code 1 and `HTTP error 404` detection.
   - `test_tier2_ai_fetch_dns_failure`: Asserts exit code 1 and `ENOTFOUND` handling on invalid domain.
   - `test_tier2_ai_fetch_redirect_loop`: Asserts redirect overflow guard limits traversal to 5 hops.
   - `test_tier2_http_status_500_handling`: Asserts server error recovery in fetch oracle.
   - `test_tier2_network_timeout_enforcement`: Asserts timeout abort on unresponsive network socket.
   - `test_tier2_cdp_port_connection_refused`: Asserts graceful handling when connecting to closed port.
3. **Truncation & Buffer Boundaries**:
   - `test_tier2_ai_fetch_8000_char_boundary_exact`: Validates exact 8,000-character payload without clipping.
   - `test_tier2_ai_fetch_8001_char_boundary_truncated`: Validates 8,001-character payload strictly sliced to 8,000.
   - `test_tier2_ai_fetch_small_payload_unaltered`: Validates 500-byte small payload preserved 100%.
   - `test_tier2_large_payload_no_overflow`: Validates 100KB payload truncated without memory overrun.
   - `test_tier2_search_query_extreme_length`: Validates handling of extreme 1,024-character query string.
   - `test_tier2_byteslice_bounds_violation`: Validates `ByteSlice` out-of-bounds sub-slice rejection.
4. **Schema Drift & Selector Exhaustion**:
   - `test_tier2_selector_fallback_tier1_missing`: Validates fallback to Tier 2 when Tier 1 fails.
   - `test_tier2_selector_fallback_tier1_tier2_missing`: Validates fallback to Tier 3 when Tiers 1-2 fail.
   - `test_tier2_selector_fallback_tier123_missing`: Validates fallback to Tier 4 when Tiers 1-3 fail.
   - `test_tier2_selector_all_tiers_exhausted_schema_drift`: Validates `SCHEMA_DRIFT` error when all 4 tiers fail.
   - `test_tier2_checkpoint_assertion_mismatch`: Validates execution halt on checkpoint condition failure.
   - `test_tier2_unsupported_action_type_error`: Validates parser error on unknown action node.
5. **Persistence & Crash Resilience**:
   - `test_tier2_atomic_write_rename_sibling_temp`: Validates sibling temp file creation and atomic rename.
   - `test_tier2_atomic_write_rename_parent_dir_fsync`: Validates parent directory fsync execution.
   - `test_tier2_wal_torn_record_detection`: Validates CRC-32 checksum failure on torn/truncated record.
   - `test_tier2_wal_valid_record_verification`: Validates clean CRC-32 and Fletcher-32 verification on intact record.
   - `test_tier2_zero_byte_write_rejection`: Validates rejection of NULL buffer or zero-length atomic write.
   - `test_tier2_arena_capacity_exhaustion`: Validates monotonic arena memory saturation returns NULL without crash.

### 4.3 Tier 3: Cross-Feature Interactions (Pairwise Combinations)
Tests 6 distinct multi-feature combinations:
1. `test_tier3_zero_mouse_truncation_to_caching_fallback`: Pairs `ai-fetch` 8k character truncation with cached headless browser PDP extractor, recovering complete specifications.
2. `test_tier3_dual_mcp_autoconnect_vs_cft_flags`: Pairs MCP server `--autoConnect` binding with Chrome for Testing `--disable-blink-features=AutomationControlled` flag suppression (`webdriver=false`).
3. `test_tier3_arena_memory_with_schema_parsing`: Pairs monotonic `Arena` memory allocation with complete Web Action Schema AST parsing, validating zero dynamic heap allocation.
4. `test_tier3_cascading_selector_with_checkpoint_validation`: Pairs Tier 2 ARIA fallback selector resolution with `assert_element_exists` and `assert_url_contains` checkpoints.
5. `test_tier3_token_accounting_with_execution_routing`: Pairs token mathematical budget models with runtime query classification and path dispatch.
6. `test_tier3_atomic_persistence_with_workflow_cache`: Pairs in-memory workflow cache AST serialization with crash-resilient `atomic_write_rename` and CRC-32 verification.

### 4.4 Tier 4: Real-World Scenarios (End-to-End Workflows)
Tests 6 production e-commerce scenarios:
1. `test_tier4_scenario_catalog_search_sponsored_filter`: Amazon search navigation (`/s?k=logitech+wireless+mouse`), card extraction, sponsored banner filtering (`puis-sponsored-label-text`), and organic product extraction.
2. `test_tier4_scenario_canonical_pdp_resolution_specs`: URL tracking parameter stripping, canonical `/dp/{asin}` navigation, buy-box extraction, and 26-row technical specifications table parsing.
3. `test_tier4_scenario_add_to_cart_interstitial_handling`: Primary buy-box button triggering (`#add-to-cart-button`), warranty modal detection and dismissal (`#attachSiNoCoverage`), and smart-wagon transition.
4. `test_tier4_scenario_cart_audit_subtotal_math`: Cart view navigation (`/gp/cart/view.html`), line-item ASIN match verification, subtotal extraction, and mathematical assertion $\sum (\text{item\_price} \times \text{qty}) == \text{subtotal}$.
5. `test_tier4_scenario_golden_boundary_safety_halt`: Detection of checkout gate (`input[name="proceedToRetailCheckout"]`), mandatory automated stop, and structured output contract delivery (`SUCCESS_AWAITING_HUMAN_PAYMENT`).
6. `test_tier4_scenario_full_end_to_end_pipeline`: Composite execution of the entire multi-stage workflow in an unbroken pipeline, tracking cumulative tokens and wall-clock latency.

---

## 5. Test Runner Invocation & Interfaces

The test suite compiles into a high-performance native C11 executable:  
`/home/randombro/knowledge_base/web_automation/bin/e2e_test_runner`

### 5.1 Command-Line Syntax
```bash
/home/randombro/knowledge_base/web_automation/bin/e2e_test_runner [OPTIONS]
```

### 5.2 Supported Flags
| Flag | Description | Default |
|:---|:---|:---|
| `--all` | Execute all test tiers (Tiers 1, 2, 3, 4) | Yes |
| `--tier1` | Execute Tier 1 Feature Coverage (Isolation) tests only | No |
| `--tier2` | Execute Tier 2 Boundary & Corner Case tests only | No |
| `--tier3` | Execute Tier 3 Cross-Feature Interaction tests only | No |
| `--tier4` | Execute Tier 4 Real-World E-Commerce Scenario tests only | No |
| `--filter <str>` | Filter tests matching case-insensitive substring `<str>` | None |
| `--json <path>` | Export structured test results to machine-readable JSON | None |
| `--verbose` | Output detailed diagnostic and timing messages | False |
| `--help` | Display command-line usage and manual | - |

### 5.3 Build Targets
The build system in `/home/randombro/knowledge_base/web_automation/Makefile` provides standard targets:
```bash
# Build the test runner
make e2e_test_runner

# Execute the complete E2E test suite
make e2e_test

# Clean build artifacts
make clean
```

---

## 6. Pass/Fail Thresholds & Statutory Quality Gates

The test suite enforces strict binary quality gates. Any violation constitutes an immediate rejection:

1. **Pass Rate Threshold**: **100.0% Required**.
   - Zero test failures allowed ($Failed == 0$).
   - All 72 tests must pass on the target host environment.
2. **Compiler & Toolchain Compliance**:
   - Zero compiler warnings permitted under `-Wall -Wextra -Werror -Wpedantic`.
   - Hardened flags strictly applied: `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fstack-clash-protection -fPIE -pie -Wl,-z,relro,-z,now`.
3. **Zero-Placeholder Mandate**:
   - Absolute prohibition of `TODO`, `/* stubs */`, `FIXME`, or incomplete routines across all source and test files.
4. **Memory Safety & Zero-Heap Architecture**:
   - Zero memory leaks under AddressSanitizer and UndefinedBehaviorSanitizer.
   - All parsing operations execute within monotonic `Arena` memory pools.
5. **Crash-Resilient Persistence**:
   - All disk mutations verified via atomic write-rename and parent directory fsync.
6. **Publication Artifact**:
   - Upon successful execution, the runner produces `test_results.json` and updates `TEST_READY.md` certifying readiness for Track A milestone verification.

---

*Certified by `e2e_test_writer` — Track B Testing Team*  
*Timestamp: 2026-11-06T23:25:00Z*

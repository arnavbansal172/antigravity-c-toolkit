# Web Automation, Anti-Bot Evasion & Deterministic Interaction Caching Module

A hardened, production-grade systems engineering module within the Enterprise Indian DPI & Hardened Systems C Knowledge Base (`/home/randombro/knowledge_base/`).

This module provides **empirical browser automation research, stealth anti-bot evasion blueprints, deterministic interaction caching schemas, token credit minimization models, and a crash-safe Pure C11 execution engine** designed strictly for high-assurance autonomous agent operations on the host workstation.

---

## Epistemic Pipeline & Architectural Governance

Every standard, protocol, and deliverable in this module is governed by the **4-Stage Epistemic Research Pipeline**:

```
┌────────────────────────────────────────────────────────────────────────────────────────┐
│                        4-STAGE EPISTEMIC RESEARCH PIPELINE                             │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ 1. INGESTION                                                                           │
│    - W3C WebDriver Specification (Section 10.3 navigator.webdriver)                   │
│    - Chrome DevTools Protocol (CDP) Specification v1.3 (Runtime, Page, Network)        │
│    - IETF RFC 8942 (HTTP Client Hints) & IETF RFC 8943 (Sec-CH-UA)                     │
│    - JA4+ Network Fingerprinting Standard (Salesforce / Fox-IT)                       │
│    - Chromium Blink Source Code (RuntimeEnabledFeatures, V8 Inspector)                 │
│    - Enterprise Anti-Bot Specifications (Cloudflare, DataDome, Akamai, PerimeterX)     │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ 2. DISSECTION                                                                          │
│    - Empirical benchmarking: Sannysoft, Rebrowser Bot Detector, httpbin wire headers   │
│    - Autopsy of 6 root-cause evasion failures: UA/Sec-CH-UA version delta,             │
│      SwiftShader device ID 0x0000C0DE, CDP Runtime.enable console getter traps,        │
│      media query pointer mismatch, decoupled MCP architecture, and TLS JA4 divergence  │
│    - Quantitative token burn analysis: Multi-turn visual DOM vs Zero-mouse vs Cache   │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ 3. SYNTHESIS                                                                           │
│    - Hardened Evasion Blueprint (Dynamic Sec-CH-UA override, isolated execution worlds,│
│      Mesa Intel Iris Xe GPU via Xvfb :99, kinematic mouse trajectories)                │
│    - Unified MCP architecture via --autoConnect to DevToolsActivePort                  │
│    - Dual-Track Extraction Strategy: Zero-Mouse (Track A) vs Hardened Browser (Track B) │
│    - Host Invariants: Battery-less AC mains power safety & 4.6 GiB zero-heap model     │
├────────────────────────────────────────────────────────────────────────────────────────┤
│ 4. IMPLEMENTATION & VALIDATION                                                         │
│    - Declarative interaction caching schemas (JSON Schema & YAML specifications)       │
│    - Live-verified production e-commerce workflows (Amazon search, PDP, cart audit)    │
│    - Pure C11 interaction cache engine (web_cache.h / web_cache.c per GEMINI.md)       │
│    - Crash-resilient persistence: atomic_write_rename() and sys_wal.h journaling       │
│    - Military defense-in-depth compiler toolchain (-Wall -Wextra -Werror -O2)         │
│    - 100% passing E2E test verification suites (Tiers 1-4)                             │
└────────────────────────────────────────────────────────────────────────────────────────┘
```

---

## Directory & File Layout

```
/home/randombro/knowledge_base/web_automation/
├── README.md                            # Master module index, 4-Stage Epistemic pipeline, grep catalog
├── RESEARCH_REPORT.md                   # Formal methodology audit, anti-bot evaluation & CDP analysis
├── ARCHITECTURE.md                      # Hardened runtime architecture, dual MCP binding & evasion blueprint
├── TOKEN_OPTIMIZATION.md                # Quantitative token models, cost analysis & zero-mouse evaluation
├── schemas/
│   ├── web_action_schema.json          # Formal JSON Schema specification for interaction caching
│   └── web_action_schema.yaml          # Human-readable YAML interaction caching specification
├── workflows/
│   ├── ecommerce_amazon_search_cart.json # Live-verified production e-commerce workflow (JSON)
│   └── ecommerce_amazon_search_cart.yaml # Live-verified production e-commerce workflow (YAML)
├── include/
│   └── web_cache.h                     # Pure C11 zero-heap interaction cache parser & validator
├── src/
│   └── web_cache.c                     # Pure C11 crash-resilient implementation (atomic write-rename & arena)
├── lib/
│   └── libweb_cache.a                  # Compiled static library for Pure C11 engine
├── tests/
│   ├── test_web_cache.c                # Pure C unit test suite (38 tests)
│   ├── test_web_cache_adversarial.c    # Pure C wire & persistence adversarial suite (15 tests)
│   ├── test_adversarial_m4.c           # Pure C schema & checkout gate adversarial suite (17 tests)
│   ├── stress_challenger_m5_it2.c      # Pure C adversarial stress test harness (74 tests)
│   ├── stress_token_economics.c        # Monte Carlo & parametric token economics stress test
│   └── e2e/                            # Integrated C11 E2E test suite (Tiers 1-4, 80 tests)
├── bin/
│   ├── test_web_cache                  # Compiled unit test binary
│   ├── test_web_cache_adversarial      # Compiled wire adversarial test binary
│   ├── test_adversarial_m4             # Compiled schema adversarial test binary
│   ├── stress_challenger_m5_it2        # Compiled Challenger stress test binary
│   └── e2e_test_runner                 # Compiled integrated E2E test runner binary
├── Makefile                            # Hardened build system (-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3, sast, sanitize)
└── TEST_READY.md                       # E2E test readiness certificate
```

---

## Master Feature Inventory & Tracking Matrix

| # | Feature | Category | Description | Milestone | Status | Implementation Files / Artifacts |
|---|---------|----------|-------------|-----------|--------|----------------------------------|
| 1 | Chrome for Testing Flag Audit | Anti-Bot Research | Empirical audit of CfT v158 flags (`--headless=new`, `--disable-blink-features=AutomationControlled`) | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§1.1, §2.1, §2.2), `ARCHITECTURE.md` (§1.1) |
| 2 | AutomationControlled Evaluation | Anti-Bot Research | Verification of `navigator.webdriver` suppression and evasion boundaries | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§1.2, §2.2, §3.1), `ARCHITECTURE.md` (§1.2) |
| 3 | Dual MCP Binding Analysis | Architecture | Process hierarchy analysis of Chrome DevTools MCP and Playwright MCP | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§1.3, §4.1), `ARCHITECTURE.md` (§2.1–§2.3) |
| 4 | Modern Anti-Bot Comparative Benchmark | Anti-Bot Research | Comparative benchmark against Cloudflare, DataDome, Akamai, PerimeterX, FingerprintJS | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§3.1–§3.3), `ARCHITECTURE.md` (§1.3) |
| 5 | CDP Protocol Leak Analysis | Anti-Bot Research | Analysis of `Runtime.enable` console argument serialization inspection leaks and getter traps | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§2.3, §3.2), `ARCHITECTURE.md` (§1.4) |
| 6 | GPU SwiftShader Leak Analysis | Anti-Bot Research | Detection of `0x0000C0DE` SwiftShader CPU emulation and Xvfb hardware GPU remediation | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§2.4, §4.3), `ARCHITECTURE.md` (§1.5) |
| 7 | UA & Client Hints Reconciliation | Anti-Bot Research | Identification of Chrome 133 vs CfT 158 `platformMismatch` and `Sec-CH-UA` brand remediation | M1 | **COMPLETED** | `RESEARCH_REPORT.md` (§2.5, §4.2), `ARCHITECTURE.md` (§1.3) |
| 8 | Global Knowledge Base Alignment | Governance | Structural integration of web automation under the 4-Stage Epistemic Research Pipeline | M1 | **COMPLETED** | `README.md` (§Epistemic Pipeline), `RESEARCH_REPORT.md` (§5), `ARCHITECTURE.md` (§5) |
| 9 | Architecture & Evasion Blueprint | Architecture | Comprehensive architecture document detailing bot evasion, MCP hardening, and host integration | M1 | **COMPLETED** | `ARCHITECTURE.md` (§1–§5) |
| 10 | Interaction Caching Schema Definition | Caching Engine | Declarative JSON/YAML specification for deterministic browser interaction caching | M2 | **COMPLETED** | `schemas/web_action_schema.json`, `schemas/web_action_schema.yaml`, `include/web_cache.h` |
| 11 | Multi-Tiered Selector Cascading Hierarchy | Caching Engine | 4-tier selector resolution: Data Attributes/IDs -> ARIA -> Scoped CSS -> XPath | M2 | **COMPLETED** | `schemas/web_action_schema.json`, `include/web_cache.h`, `src/web_cache.c` |
| 12 | Deterministic Checkpoints & Assertions | Caching Engine | State assertions (`assert_url`, `assert_element_exists`, `assert_array_min_length`, `assert_equals`) | M2 | **COMPLETED** | `schemas/web_action_schema.json`, `include/web_cache.h`, `src/web_cache.c` |
| 13 | Production E-Commerce Search & Catalog | Workflows | Real-world search navigation, result card extraction, and sponsored item filtering | M2 | **COMPLETED** | `workflows/ecommerce_amazon_search_cart.json` (Steps 1–3), `workflows/ecommerce_amazon_search_cart.yaml` |
| 14 | Canonical PDP Resolution & Specs Extraction | Workflows | Canonical `/dp/{asin}` URL normalization, buy-box extraction, and 26-row technical specs extraction | M2 | **COMPLETED** | `workflows/ecommerce_amazon_search_cart.json` (Steps 4–5), `workflows/ecommerce_amazon_search_cart.yaml` |
| 15 | Add-to-Cart Action & Interstitial Handling | Workflows | Deterministic add-to-cart button trigger, smart-wagon handling, and warranty popover dismissal | M2 | **COMPLETED** | `workflows/ecommerce_amazon_search_cart.json` (Steps 6–7), `workflows/ecommerce_amazon_search_cart.yaml` |
| 16 | Cart Audit, Math Validation & Safety Gate | Workflows | Line-item ASIN verification, subtotal math assertion, and golden boundary halt before checkout | M2 | **COMPLETED** | `workflows/ecommerce_amazon_search_cart.json` (Steps 8–10), `include/web_cache.h`, `src/web_cache.c` |
| 17 | Quantitative Token Consumption Models | Token Economy | Mathematical and empirical token accounting across exploratory, zero-mouse, and cached workflows | M3 | **COMPLETED** | `TOKEN_OPTIMIZATION.md` (§1, §2), `tests/stress_token_economics.c` |
| 18 | Zero-Mouse Tooling Evaluation | Token Economy | Analysis of `ai-search` and `ai-fetch` token efficiency, 8k truncation boundary, and TLS signatures | M3 | **COMPLETED** | `TOKEN_OPTIMIZATION.md` (§3) |
| 19 | Cost & Latency Benchmark Across LLM Tiers | Token Economy | Cost comparison per 1,000 flows for Claude 3.5 Sonnet, GPT-4o, and Gemini Flash | M3 | **COMPLETED** | `TOKEN_OPTIMIZATION.md` (§4), `tests/stress_token_economics.c` |
| 20 | Token Minimization Enforcement Guidelines | Token Economy | Formal execution hierarchy rules prioritizing Tier 0 and Tier 1 over visual exploratory scraping | M3 | **COMPLETED** | `TOKEN_OPTIMIZATION.md` (§5) |
| 21 | Battery-less Mains Power Crash Resilience | Systems Core | Integration with `atomic_write_rename()` and Write-Ahead Logging (`sys_wal.h`) for power safety | M4 | **COMPLETED** | `include/web_cache.h`, `src/web_cache.c`, `tests/test_web_cache_adversarial.c` |
| 22 | Zero-Heap Arena Memory Model | Systems Core | Integration with monotonic `Arena`, `ArenaTemp`, and `ByteSlice` primitives within 4.6 GiB ceiling | M4 | **COMPLETED** | `include/web_cache.h`, `src/web_cache.c`, `tests/test_web_cache.c` |
| 23 | Pure C11 Interaction Cache Engine | Systems Core | Pure C11 implementation (`include/web_cache.h`, `src/web_cache.c`) parsing and validating schemas | M4 | **COMPLETED** | `include/web_cache.h`, `src/web_cache.c`, `lib/libweb_cache.a` |
| 24 | Hardened C Toolchain & Static Analysis | Systems Core | Defense-in-depth flags (`-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3 -fPIE -pie`), `sast`, ASan/UBSan | M4 | **COMPLETED** | `Makefile` (`CFLAGS`, `sast`, `sanitize`), `tests/e2e/Makefile` |
| 25 | Dongle Modem Safety Compliance | Hardware Guard | Compliance with Huawei E3372h MTD/flash write protection rules (`dongle_is_safe_at_command()`) | M4 | **COMPLETED** | `Makefile` (`check-dongle-safety`), `include/web_cache.h`, `src/web_cache.c`, `tests/test_adversarial_m4.c` |
| 26 | E2E Test Suite Execution (100% Pass) | Quality Gate | Track B opaque-box verification across feature coverage, boundaries, combinations, and scenarios | M5 | **COMPLETED** | `tests/e2e/test_runner.c`, `tests/e2e/test_tier*.c`, `bin/e2e_test_runner`, `lib/libweb_cache.a` (80 tests) |
| 27 | Tier 5 Adversarial Coverage Hardening | Quality Gate | White-box stress testing, fault injection, and adversarial edge-case verification | M5 | **COMPLETED** | `tests/test_web_cache_adversarial.c`, `tests/test_adversarial_m4.c`, `tests/stress_challenger_m5_it2.c`, `Makefile` (`test_adversarial`, 106 tests across 3 suites) |

---

## Comprehensive Test Verification Summary (224 Passing Tests)

The entire web automation module is verified across unit, adversarial, stress, and end-to-end tiers under full defense-in-depth flags with 100% pass rate:

| Test Suite | Binary Target | Test Count | Pass Rate | Scope |
|---|---|:---:|:---:|---|
| **Unit Tests** | `bin/test_web_cache` | 38 | **100% (38/38)** | Pure C AST parsing, arena allocation, slice operations, checkpoints |
| **Wire & Persistence Adversarial** | `bin/test_web_cache_adversarial` | 15 | **100% (15/15)** | Torn binary archives, CRC/Fletcher bit flips, power-safe atomic persistence |
| **Schema & Safety Adversarial** | `bin/test_adversarial_m4` | 17 | **100% (17/17)** | Malformed JSON schema mutations, golden checkout safety gate enforcement |
| **Challenger Adversarial Stress** | `bin/stress_challenger_m5_it2` | 74 | **100% (74/74)** | Uninitialized arena memory, omitted selector tiers, saturation gradients, WAL torn writes |
| **Integrated E2E Suite (Tiers 1–4)** | `bin/e2e_test_runner` | 80 | **100% (80/80)** | Opaque-box verification of features, boundaries, combinations, and enterprise scenarios |
| **Total Verified Test Suite** | — | **224** | **100.0% (224/224)** | **Zero warnings, 0 CWE SAST defects, zero ASan/UBSan memory leaks** |

---

## Fast Grep & Terminal Retrieval Index

All technical documents and schemas in this module are optimized for `<1ms` local keyword search via `grep` or `ripgrep`:

```bash
# 1. Search for Anti-Bot detection vectors and root causes
rg -i "runtimeenableleak|swiftshader|platformmismatch|0x0000c0de" knowledge_base/web_automation/

# 2. Search for Client Hints and User-Agent reconciliation
rg -i "sec-ch-ua|useragentoverride|client hints" knowledge_base/web_automation/

# 3. Search for CDP Isolated Worlds and rebrowser mitigation
rg -i "isolatedworld|createisolatedworld|runtime\.enable" knowledge_base/web_automation/

# 4. Search for Hardware GPU acceleration and Xvfb configuration
rg -i "xvfb|iris xe|renderd128|mesa" knowledge_base/web_automation/

# 5. Search for Power Safety, Atomic Write-Rename, and WAL patterns
rg -i "atomic_write_rename|sys_wal|ac mains|battery-less" knowledge_base/web_automation/

# 6. Search for Zero-Heap Arena memory allocation rules
rg -i "arena_alloc|arenatemp|byteslice|zero-heap" knowledge_base/web_automation/

# 7. Search for Token Optimization models and cost savings
rg -i "99\.5%|zero-mouse|token burn|claude sonnet" knowledge_base/web_automation/

# 8. Search for E-Commerce selector hierarchy and checkpoints
rg -i "selector_catalog|assert_url|assert_equals|golden_boundary" knowledge_base/web_automation/
```

---

## Statutory & Host Invariant Mandates

All engineering implementations within this module strictly enforce the host invariants defined in `/home/randombro/GEMINI.md`:

1. **Pure C Requirement**: All persistent parsers, utilities, and validation engines must be implemented strictly in pure C11 under strict flags (`-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fPIE -pie`). External high-level runtimes (Node.js, Python) are restricted strictly to external bridge interfaces.
2. **Zero-Placeholder Guarantee**: Complete prohibition of `TODO`, `/* stubs */`, or mock implementations.
3. **Power-Safe Atomic Persistence**: Host runs on raw AC mains without battery. All file updates must use atomic write-rename with directory `fsync` to eliminate 0-byte file corruption on ext4.
4. **Zero-Heap Memory Model**: Bounded within the 4.6 GiB host memory ceiling using bump-pointer `Arena` allocators and length-prefixed `ByteSlice` primitives.
5. **Dongle Protection**: Absolute prohibition of raw `/dev/mtd*` access or flashing AT commands to protect the Huawei E3372h modem calibration matrix.

# PROJECT & USER PREFERENCES MEMORY

## 1. Core Development Rules
* **MANDATORY PROGRAMMING LANGUAGE:** Whenever the user asks to develop, create, or build any software, utility, tool, library, or engine, **IT MUST BE WRITTEN EXCLUSIVELY IN PURE C** (standard C99/C11, built from scratch with clean Makefiles, strict compiler flags `-Wall -Wextra -Werror -O2`, and zero high-level scripting or runtime dependencies like Python or Node unless explicitly commanded).
* **TOOLCHAIN HARDENING:** Native GCC on Linux x86_64 (Tiger Lake AVX2/AVX-512) enforcing defense-in-depth flags: `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fstack-clash-protection -fPIE -pie -Wl,-z,relro,-z,now`.
* **ZERO-PLACEHOLDER MANDATE:** Strict prohibition of placeholder code (`// TODO`, `/* add logic here */`, incomplete stubs). All headers, structs, and routines must be fully implemented, compilable under `-Wall -Wextra -Werror`, and self-contained.
* **VERSION CONTROL:** Every project is initialized as a clean Git repository tracking all source, headers, Makefiles, tests, documentation, and configuration files, ready to push to GitHub.

---

## 2. Host Hardware Truth & Reality Constraints

### 2.1 Host Laptop Specifications
* **Operating System:** Linux (EndeavourOS / Arch Linux x86_64, Kernel 7.2.x, i3wm).
* **Processor:** 11th Gen Intel Core i3-1125G4 (4 cores / 8 threads @ 2.00GHz, Tiger Lake microarchitecture, AVX2, AVX-512, VNNI).
  - All compute routines leverage hardware SIMD without exceeding thread limits.
* **Memory Ceiling:** 8 GB Total (~4.9 GB available ceiling).
  - Strict zero-heap memory architecture: bump-pointer arena allocators (`sys_core.h`), stack scratchpads, bounded slices (`ByteSlice`), and circular buffers.
  - Runtime dynamic heap allocations (`malloc`/`free`) are strictly forbidden in wire parsing and hot paths to prevent OOM killer invocation.
* **Storage:** 512 GB NVMe SSD (436 GB available).
* **Execution Boundary:** 100% local execution on host hardware with zero cloud dependencies.

### 2.2 Power Supply Reality & Crash-Resilient Persistence
* **Mains Power Configuration:** The host laptop operates 24/7 on direct A/C mains power with **NO BATTERY PRESENT**.
* **Abrupt Power Loss Invariant:** Any power disconnect or voltage fluctuation causes instantaneous machine power loss without OS shutdown grace periods or cache flush cycles.
* **Persistence Safeguards:**
  1. **Atomic Write-Rename:** Implemented via `atomic_write_rename()` (`sys_core.h`): creates a sibling temporary file, writes payload, calls `fsync(fd)`, closes `fd`, executes atomic `rename()`, opens the parent directory, calls `fsync(dir_fd)`, and closes `dir_fd`. Completely eliminates 0-byte file truncation and inode corruption.
  2. **Write-Ahead Logging (WAL):** Implemented via `sys_wal.h`: append-only journaling with magic `WAL1` framing, 32-byte file header, 40-byte record header, CRC-32 / Fletcher-32 checksums, strictly monotonic Log Sequence Numbers (LSN), and automatic torn-write excision on startup crash recovery.

### 2.3 Cellular Hardware Truth: Huawei 4G USB Dongle (E3372h-607)
* **Model & Board:** Huawei E3372h-607 (Board: `CL2E3372HM Ver.A`).
* **Silicon Architecture:** HiSilicon Balong V7R11 SoC (Dual-core: ARM Cortex-A9 Application Core + ARM Cortex-R4 Baseband DSP Core).
* **Internal Storage & Memory:** 128 MB SLC NAND Flash, 64 MB / 128 MB RAM shared between DSP and Linux OS.
* **Firmware Version:** `21.200.07.00.00` (Stick Mode).
* **IMEI:** `<REDACTED_IMEI>`.
* **Carrier Lock:** Factory Unlocked (`^CARDLOCK: 2,10,0`).
* **LTE Bands Supported:** Cat 4 (B1, B3, B7, B8, B28, B40).
* **Active USB Layout (`12d1:1506`):**
  - Interface 0: `pcui` (AT control / diagnostics)
  - Interface 1: `3g_modem` (Modem stream)
  - Interface 2: `ncm` (High-speed CDC-NCM Ethernet)
  - Interface 3: `mass` (Virtual CD-ROM)
  - Interface 4: `mass_two` (MicroSD storage)
* **Wi-Fi Reality:** The E3372h contains **NO on-board 802.11 Wi-Fi radio and NO Wi-Fi antenna** (unlike the E8372 "Wingle"). It cannot emit a Wi-Fi hotspot from a wall charger alone. Hotspot sharing requires a host with a Wi-Fi chip (laptop Mobile Hotspot or paired Raspberry Pi Zero 2 W / OpenWrt pocket router).
* **Flash Caution & Protection Guard:**
  - Never wipe internal NAND flash partitions (`xloader`, `fastboot`, `zImage`, `rootfs`, `NVRAM`/`OEMINFO` / `mtd3`).
  - Partition `mtd3` contains factory RF calibration matrices; wiping causes permanent bricking requiring PCB testpad shorting ("needle method") to attempt recovery.
  - Guard: `include/dongle_safety.h` and `make check-dongle-safety` strictly prohibit raw `/dev/mtd*` access and firmware-flashing commands (`AT^GODLOAD`, `AT^NVWREX`, `AT^FLASH`, `DATALOCK`).

---

## 3. Dedicated C Engineering Skills Catalog (9 Skills)

Canonical location: `/home/randombro/.agents/skills/` (symlinked into `~/.gemini/skills/` and `~/.claude/skills/`).

1. `linux-kernel-dev`: Linux kernel module development, kbuild system, device drivers (char, block, net, USB), Netlink sockets, eBPF in pure C, and low-level kernel space engineering.
2. `bluetooth-c-dev`: Linux BlueZ and pure C Bluetooth engineering using `AF_BLUETOOTH`, HCI, L2CAP, and RFCOMM sockets without external high-level runtimes.
3. `wifi-nl80211-c`: Wireless subsystem programming in pure C using Generic Netlink (`nl80211`), `cfg80211`, raw Netlink sockets, Wi-Fi interface control, frame injection, and station monitoring.
4. `os-dev-scratch`: Bare-metal OS development from scratch in freestanding C99/C11 and assembly (x86/ARM), custom bootloaders, GDT/IDT, paging, interrupt handling, and hardware initialization.
5. `ai-ml-c-engine`: Pure C neural network engines, transformer models (`llama2.c`, `llm.c`), tensor math, matrix multiplication, SIMD optimization, and zero-dependency machine learning architectures.
6. `games-c-dev`: Pure C game development using Raylib, SDL2, SDL3, software rasterization, 2D/3D math, physics, frame pacing, and hardware-accelerated graphics.
7. `deep-spec-analyzer`: Procedural method for dissecting primary technical standards, binary wire protocols, XML/JSON schemas, cryptographic trust blocks, and API contracts into C99/C11 types without omitting data fields.
8. `sec-compliance-auditor`: Rule-by-rule auditing and enforcement for pure C code against SEI CERT C, MISRA C:2012/2023, NIST SP 800-218 (SSDF), and memory safety hardening standards.
9. `protocol-fsm-generator`: Design and implementation pattern for non-blocking, deterministic Finite State Machines (FSM) in pure C for network protocols, banking switches (UPI, RuPay, ISO 8583), and modem AT command loops.

---

## 4. Hardened C Systems Stack & Production Engine Index

Complete production-grade pure C11 implementations located in `include/` and `src/`:

### 4.1 Systems Core & Power-Safe Persistence
* `include/sys_core.h` & `src/sys_core.c`:
  - `Arena` bump-pointer allocator with AVX-512 64-byte alignment, scratchpad rollback (`ArenaTemp`), and capacity bounds checking.
  - `ByteSlice` length-prefixed slice with constant-time equality comparator (`byte_slice_equals_constant_time` resisting CWE-208 timing attacks).
  - `RingBuffer` lock-free single-producer single-consumer circular queue with cache-line alignment eliminating false sharing.
  - `atomic_write_rename()` crash-resilient file persistence with parent directory `fsync`.
* `include/sys_wal.h` & `src/sys_wal.c`:
  - Write-Ahead Logging (`WAL1` magic, CRC-32 / Fletcher-32 checksums, LSN sequencing, automatic torn-write detection and recovery).
* `include/dongle_safety.h`:
  - Runtime assertion guards rejecting dangerous AT flashing commands and raw `/dev/mtd*` paths.

### 4.2 Indian Digital Public Infrastructure (DPI) & Identity Engines
* `include/dpi_identity.h` & `src/dpi_identity.c`:
  - Verhoeff Dihedral $D_5$ check-digit engine (`verhoeff_validate`, `verhoeff_compute_check_digit`) with 100% error detection.
  - UIDAI Offline Secure QR Code v2 parser (`aadhaar_qr_parse_delimiters`, `aadhaar_qr_extract_demographics`) with 15-delimiter bounding preserving raw JPEG-2000 photos and 256-byte RSA signatures.
  - UIDAI Auth 2.5 PID block AES-256-GCM encryption and RSA-2048 OAEP session key wrapping (`uidai_encrypt_pid_block`, `uidai_decrypt_pid_block`).
  - CBDT PAN syntax and entity validator (`pan_validate_format`, `pan_verify_name_initial`).
  - Protean (TIN-NSDL) Online PAN Verification REST API JSON serializer/parser (`protean_opv_serialize_request`, `protean_opv_parse_response`).
  - ReBIT Account Aggregator (AA) 7-state consent FSM and X25519 ECDH + AES-256-GCM data encryption (`rebit_consent_transition`, `rebit_compute_shared_secret`, `rebit_derive_session_key`).
  - NPCI NACH Mandate Management System (`nach_validate_umrn`, `nach_serialize_pain009`).
  - Bharat Bill Payment System switch schemas (`bbps_validate_txn_id`, `bbps_serialize_bill_fetch_request`, `bbps_serialize_bill_pay_request`).
* `include/kite_ticker.h` & `src/kite_ticker.c`:
  - Zerodha Kite Connect v3 REST API authentication checksum (`kite_compute_checksum`).
  - High-throughput binary WebSocket ticker parser (`kite_ticker_parse_frame`, `kite_parse_binary_packet`) unpacking 8B LTP, 28B/32B Index Quote, 44B Quote, and 184B Full packets (with 10-level market depth) using hardware `movbe` instructions and segment price divisors (100.0, 10000.0, 10000000.0).

### 4.3 Native Payments Switches & Financial Messaging
* `include/upi_switch.h` & `src/upi_switch.c`:
  - NPCI UPI 2.0 native payment switch without intermediate aggregators.
  - Strict 35-character alphanumeric transaction ID validator and generator (`upi_validate_txn_id`, `upi_generate_txn_id`).
  - Cryptographic Trust Block token generator and RSA-2048/SHA-256 signer (`upi_generate_trust_token`, `upi_sign_trust_token`).
  - 8-slot software HSM session manager (`upi_hsm_session_init`, `upi_hsm_load_key`, `upi_hsm_sign_digest`).
  - `<upi:ReqPay>` XML serializer and zero-copy `<upi:RespPay>` callback parser.
  - 11-state non-blocking asynchronous FSM handling synchronous HTTP ACK/NAK and decoupled callbacks (`upi_fsm_transition`).
* `include/payments_iso.h` & `src/payments_iso.c`:
  - Pure C ISO 8583 financial messaging engine (`iso8583_parse`, `iso8583_pack`, `bcd_encode`, `bcd_decode`) handling primary/secondary bitmaps, packed BCD amounts, and LLVAR/LLLVAR variable fields with zero heap allocations.
  - Pure C ISO 20022 XML engine (`iso20022_parse_pacs008`, `iso20022_parse_pacs002`, `iso20022_serialize_pacs002`, `iso20022_parse_pain001`, `iso20022_parse_camt053`).
  - RuPay qSPARC BER-TLV parser (`rupay_bertlv_parse`) and electronic purse offline transit debit engine (`rupay_turnstile_verify_and_debit`).
  - RuPay Base I authorization and Base II clearing batch structures (`rupay_base1_format_auth_request`, `rupay_base2_format_tdr`, `rupay_base2_validate_batch`) using fixed 200-byte records (FHR, BHR, TDR, BTR, FTR) and interchange calculator.

### 4.4 SOC Telemetry & Security Auditing
* `include/soc_telemetry.h` & `src/soc_telemetry.c`:
  - Pure C RFC 5424 structured syslog formatter (`syslog_format_rfc5424`, `rfc5424_format_syslog`) with microsecond ISO 8601 timestamps and PRI calculation.
  - Linux auditd log event parser (`auditd_parse_event`, `auditd_parse_record_details`, `auditd_hex_decode`).
  - Real-time security anomaly engine (`auditd_detect_anomaly`) identifying unauthorized access, hardware flash tampering (`/dev/mtd*`), execution from temporary directories (`/tmp`, `/dev/shm`), and privilege escalation.
  - Non-blocking Generic Netlink audit socket subscriber (`auditd_netlink_open_readlog`, `auditd_netlink_poll_event`).

---

## 5. Statutory & Sectoral Compliance Knowledge Base (`/home/randombro/knowledge_base/`)

Master Index: `file:///home/randombro/knowledge_base/README.md`

### 5.1 Sovereign Indian Statutes (`statutory/`)
* **DPDP Act 2023** (`dpdp_act_2023.md`): Sections 1-44, Data Principal rights, Fiduciary obligations, DPBI breach notifications, Section 33 statutory penalties (up to ₹250 Cr), zero-heap PII memory erasure.
* **CERT-In Directions** (`cert_in_directions.md`): IT Act Section 70B(6), mandatory 6-hour incident reporting (20 incident types), 180-day ICT audit log retention within Indian jurisdiction, precise NTP stratum-1 clock sync with NPL/NIC.
* **RBI Payment Directives** (`rbi_payment_directives.md`, alias `rbi_directives.md`): Master Direction on Digital Payment Security Controls (ASLC, AFA, fraud monitoring), Card-on-File Tokenisation (CoFT) raw PAN storage ban, 2018 payment data localization directive (100% domestic storage, 24-hr return-and-purge).
* **Global Matrices** (`global_matrices.md`): 3-level India-first hierarchy, NIST (SP 800-53/218/160), MITRE (ATT&CK, CWE Top 25), GDPR (Arts 25 & 32), PCI-DSS v4.0, Health (HIPAA, DISHA, ABDM).

### 5.2 Indian Commercial & Sectoral Frameworks (`sectoral/`)
* **Startup India & MSME** (`startup_msme_schemes.md`): SISFS grants (₹20L/₹50L), Udyam 19-char format, PMEGP subsidies, CGTMSE credit guarantees.
* **GSTN & e-Invoice** (`gstn_einvoice_ewaybill.md`): GSTR returns, NIC e-Invoice JSON Schema v1.1, SHA-256 IRN hash algorithm, signed QR JWT verification, e-Way Bill distance validity (200 km/day).
* **FSSAI FoSCoS** (`fssai_standards.md`): 14-digit license anatomy, hygiene ratings, Schedule 4 sanitary audits.
* **Manufacturing & Trade** (`manufacturing_trade.md`): Textiles (PM MITRA, PLI, SAMARTH, Texprocil), DGFT IEC, ICEGATE customs EDI, MeitY SPECS, BIS CRS safety standards.

### 5.3 Open-Access Platforms & National Archives (`open_access/`)
* **ISRO Platforms** (`isro_platforms.md`): Bhuvan (WMS/WFS), Bhoonidhi, ISSDC planetary telemetry (Chandrayaan-1/2/3, Aditya-L1, AstroSat, Mangalyaan), MOSDAC, VEDAS.
* **DRDO Archives** (`drdo_archives.md`): DESIDOC, Defence Science Journal, TDF innovation grants, JSS 55555 environmental testing standards.
* **GoI Platforms & Compute** (`goi_platforms_compute.md`): API Setu, DigiLocker, data.gov.in, Bhashini AI, IndiaAI GPU portal, AIRAWAT supercomputer.
* **National Academic Libraries** (`national_libraries.md`): NDLI (IIT Kharagpur), SWAYAM/NPTEL, Shodhganga doctoral theses, National Library of India Kolkata.

### 5.4 Systems Manuals & Primary References (`resources/` & `references/`)
* **Systems Manuals** (`resources/systems_manuals.md`): Beej's C/Network guides, LKMPG, OSTEP concurrency/WAL, SEI CERT C, MISRA C:2012, seL4, Musl, SQLite WAL.
* **Regulatory References** (`references/regulatory_and_wire_references.md`): Gazette notifications, circulars, NPCI/UIDAI schemas, RFCs 5424/5905/7519/8446, MCP catalog.
* **OWASP API Security Matrix** (`references/owasp_api_security_matrix.md`): OWASP API Security Top 10 (2023) mapped to Indian DPI, UPI 2.0, Kite Connect, ReBIT, and pure C mitigations.

---

## 6. Complete 63-Feature Architecture Inventory

| Milestones | Scope | Status | Core Deliverables |
|---|---|---|---|
| **M1: Systems Core & Agent Unification** | Features 1–12 | DONE | Pure C arena allocator, bounded `ByteSlice`, ring buffer, atomic write-rename, WAL, compiler hardening, dongle flash safety guards, portable skill format. |
| **M2: Statutory Compliance & National Archives** | Features 13–33 | DONE | India-First statutory matrices (DPDP, CERT-In, RBI), global matrices (NIST, MITRE, GDPR, PCI-DSS, Health), sectoral schemes (Startup India, MSME, GSTN, FSSAI, Trade), ISRO/DRDO archives, GoI compute programs, national academic libraries, systems manuals. |
| **M3: Indian DPI & FinTech Verification** | Features 34–46 | DONE | UIDAI Aadhaar 2.5 XML, AES-256-GCM PID block encryption, RSA-2048 OAEP session key wrapping, Verhoeff D5 algorithm, offline QR decompression, CBDT PAN validation, Protean OPV API, ReBIT AA consent FSM & X25519, NACH/BBPS switch, Zerodha Kite Connect REST auth checksum & binary WebSocket ticker. |
| **M4: Native Payments Switches & Messaging** | Features 47–53 | DONE | NPCI UPI 2.0 XML engine, 35-char Txn ID, trust token signing, 8-slot software HSM, RuPay qSPARC BER-TLV, electronic purse transit debit, Base I/II clearing, pure C ISO 8583 engine, pure C ISO 20022 XML engine. |
| **M5: Security Verification & SOC Telemetry** | Features 54–58 | DONE | GCC `-fanalyzer` SAST harness with MITRE CWE tagging, dynamic sanitizers (ASan, UBSan, LSan), OWASP API Top 10 matrix, pure C RFC 5424 structured syslog, Linux auditd event parser & anomaly engine. |
| **M6: Universal Bootstrap, Git & Memory Sync** | Features 59–61 | DONE | `bootstrap.sh` zero-dependency setup, clean git repository tracking, master knowledge base index, and persistent memory sync (`MEMORY.md`, `GEMINI.md`). |
| **M7: Dual-Track Final Pass & Coverage Hardening**| Features 62–63 | READY | 100% pass rate across Dual Track E2E Test Suite (Tiers 1-4, 107/107 tests passing in `TEST_READY.md`) and Tier 5 adversarial stress testing (`make stress-tests`). |

---

## 7. Dual-Track Testing Infrastructure & Quality Gates

* **Authoritative Test Documentation:** `TEST_INFRA.md` (architecture, CLI, runner specification) and `TEST_READY.md` (readiness certificate, 107/107 tests passing).
* **Test Suites:**
  - Tier 1: Feature Isolation (52 tests)
  - Tier 2: Boundary & Corner Cases (39 tests)
  - Tier 3: Pairwise Combinations (10 tests)
  - Tier 4: Real-World Enterprise Workloads (6 scenarios)
* **Execution CLI:** `./bin/e2e_test_runner --all`
* **Hardened Make Targets:**
  - `make test` — Hardened unit test suite.
  - `make sast` — GCC `-fanalyzer` static analysis with MITRE CWE verification.
  - `make sanitize` — Unit tests under AddressSanitizer and UndefinedBehaviorSanitizer.
  - `make check-dongle-safety` — Audits codebase against forbidden flash/MTD write commands.
  - `make check` — Full quality gate (workspace hygiene, dongle safety, SAST, sanitizers, tests, auditd stress).
  - `make stress-tests` — Compiles adversarial stress testing suite.

---

## 8. Web Automation, Stealth Anti-Bot & Deterministic Interaction Caching Subsystem

* **Authoritative Location:** `/home/randombro/knowledge_base/web_automation/`
* **Core Documentation:**
  - `RESEARCH_REPORT.md` — Empirical anti-bot evasion analysis, CDP protocol inspection, and Cloudflare/DataDome bypass.
  - `ARCHITECTURE.md` — Multi-tier agent execution model (Tier 0 direct extraction, Tier 1 pure C11 deterministic action cache, Tier 2 unified stealth browser), 4-tier selector hierarchy (`ID/data-attr` -> `ARIA role/label` -> `CSS` -> `XPath`), and checkout safety gate.
  - `TOKEN_OPTIMIZATION.md` — Quantitative token models and Monte Carlo proofs demonstrating $\ge 99.4\%$ token reduction ($O(1)$ cached execution vs $O(N^2)$ un-cached visual DOM exploration).
  - `TEST_INFRA.md` & `TEST_READY.md` — 4-Tier test harness specification and victory certification (224 / 224 tests passing).
* **Core Schemas & Workflows:**
  - `schemas/web_action_schema.json` & `.yaml` — Formal declarative interaction caching schema.
  - `workflows/ecommerce_amazon_search_cart.json` & `.yaml` — Live-verified Amazon shopping flow (catalog search, PDP spec parsing, variant selection, modal dismissal, cart audit).
* **Pure C11 Caching Engine:**
  - `include/web_cache.h` & `src/web_cache.c` — Monotonic bump-pointer `Arena` memory allocators, bounded `ByteSlice`, crash-safe `atomic_write_rename` with directory `fsync`, and IEEE 802.3 CRC-32 integrity validation.
* **Agent Direct Interaction Tools:**
  - `ai-search "<query>"` — Direct structured JSON search (< 800ms, zero browser, zero CAPTCHA).
  - `ai-fetch <url>` — Direct clean Markdown article extraction (< 500ms, zero DOM/GPU rendering).
  - `ai-browser {start|headful|status|stop}` — Headless/headful Chrome daemon with `--disable-blink-features=AutomationControlled` (`navigator.webdriver = false`).
* **Autonomous Global Rule for All Sessions:**
  - All AI agents (Antigravity, Gemini, AGY, Claude, Teamwork) must consult `/home/randombro/knowledge_base/web_automation/` as the primary reference for web tasks.
  - Prioritize Tier 0 zero-mouse extraction (`ai-search`, `ai-fetch`) for reading and queries.
  - For complex shopping and interactive workflows, execute cached action trees from `workflows/` deterministically without repetitive exploratory scraping.
  - Enforce the non-bypassable Golden Boundary Checkout Safety Gate before financial or irreversible transactions.
* **Verification Suite (224 / 224 Tests Passing):**
  - `make test` — 38 C11 Unit Tests + 106 Adversarial Stress Tests.
  - `make sast` — GCC `-fanalyzer` static analysis (0 MITRE CWE violations).
  - `make sanitize` — Zero memory leaks, zero buffer overflows under ASan/UBSan.
  - `./bin/e2e_test_runner --all` — 80 Multi-Tier E2E Tests passing 100%.

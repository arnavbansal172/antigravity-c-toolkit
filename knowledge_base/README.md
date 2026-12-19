# Enterprise Indian DPI, Regulatory Compliance & Hardened Systems C Knowledge Base

A comprehensive, production-grade persistent engineering reference designed for building **high-assurance, memory-secure, zero-heap, low-latency, and network-centric systems** strictly in pure C99/C11 within the sovereign Indian digital ecosystem.

---

## Epistemic Pipeline & Architectural Governance

Every component, protocol, and standard in this knowledge base and repository is grounded in a rigorous **4-Stage Epistemic Research Pipeline**:
1. **Ingestion**: Direct inspection of primary technical specifications, RFCs, Gazette notifications, RBI circulars, UIDAI XML schemas, and NPCI procedural guidelines.
2. **Dissection**: Byte-by-byte breakdown of wire protocols, cryptographic trust models, packet envelopes, state machines, and statutory penalties.
3. **Synthesis**: Extraction of non-negotiable architectural invariants, data residency mandates, and hardware safety constraints.
4. **Implementation & Validation**: Pure C99/C11 data structures, zero-heap parsers, and hardened Makefiles verified against SEI CERT C, MISRA C:2012, dynamic sanitizers, and 100% passing E2E test suites.

---

## 1. Sovereign Indian Statutory Frameworks (`statutory/`)

India-first sovereign regulatory baselines establishing non-negotiable legal mandates, security controls, and operational architectures:

1. **[DPDP Act 2023 Matrix (`statutory/dpdp_act_2023.md`)](./statutory/dpdp_act_2023.md)**
   - Comprehensive mapping of Sections 1 through 44 across all 9 Chapters and Schedule.
   - Data Principal rights (Access, Correction, Erasure, Grievance, Nomination).
   - Data Fiduciary obligations, contracts with processors, and reasonable security safeguards.
   - Mandatory personal data breach notifications to the Data Protection Board of India (DPBI) and affected Data Principals.
   - Section 33 statutory financial penalty ceilings (up to ₹250 Crore for security safeguards failure, ₹200 Crore for breach notification failure).
   - Zero-heap ephemeral PII processing, memory sanitization (`explicit_bzero`), and cryptographic erasure in pure C.

2. **[CERT-In Cybersecurity Directions (`statutory/cert_in_directions.md`)](./statutory/cert_in_directions.md)**
   - Directions under Section 70B(6) of the Information Technology Act, 2000 (Order No. 20(3)/2022-CERT-In).
   - Mandatory 6-hour incident reporting window across all 20 statutory incident types (Annexure I).
   - Mandatory 180-day rolling ICT audit log retention strictly within Indian territorial jurisdiction.
   - Precise microsecond stratum-1 clock synchronization with NPL (`time.nplindia.org`) and NIC (`time.nic.in`).
   - 5-year subscriber record retention for VPS, VPN, and cloud service providers.
   - Pure C RFC 5424 structured syslog telemetry (`soc_telemetry.h`) and tamper-evident append-only journaling.

3. **[RBI Payment Directives (`statutory/rbi_payment_directives.md`)](./statutory/rbi_payment_directives.md)** *(Index Alias: [`statutory/rbi_directives.md`](./statutory/rbi_directives.md))*
   - Master Direction on Digital Payment Security Controls (ASLC validation, threat modeling, independent VAPT).
   - Dynamic Additional Factor of Authentication (AFA) cryptographically bound to transaction amount and payee.
   - Continuous real-time rule-based and behavioral fraud risk scoring.
   - Card-on-File Tokenisation (CoFT): Absolute statutory ban on merchant/aggregator storage of raw PAN, CVV, PIN.
   - 2018 Payment Data Localization Directive: 100% domestic data storage in India and strict 24-hour return-and-purge rule for overseas processing.
   - In-memory PAN scrub filters (`explicit_bzero`) and sovereign socket routing gates.

4. **[Global Compliance & India-First Harmonization (`statutory/global_matrices.md`)](./statutory/global_matrices.md)**
   - The 3-Level "India-First" compliance hierarchy (Level 1 Sovereign Statutes -> Level 2 Commercial Schemes -> Level 3 Global Engineering).
   - NIST Matrices: SP 800-53 Rev. 5 controls, SP 800-218 (SSDF v1.1 task groups), SP 800-160 cyber resiliency.
   - MITRE Matrices: ATT&CK enterprise tactics and CWE Top 25 Most Dangerous Software Weaknesses mapped to pure C mitigations.
   - GDPR Articles 25 (By Design/Default) & 32 (Technical and Organizational Measures - TOMs).
   - PCI-DSS v4.0: 12 principal requirements, Cardholder Data Environment (CDE) segmentation.
   - Healthcare Standards: HIPAA Security Rule (§ 164.312), DISHA custodianship, and ABDM federated architecture (`X25519` + AES-GCM-256 with HL7 FHIR R4).

---

## 2. Indian Commercial, MSME & Sectoral Frameworks (`sectoral/`)

Operational guidelines, identifier schemas, API specifications, and standards across core Indian economic sectors:

1. **[Startup India & MSME Schemes (`sectoral/startup_msme_schemes.md`)](./sectoral/startup_msme_schemes.md)**
   - Startup India Seed Fund Scheme (SISFS): DPIIT eligibility, milestone tranches (up to ₹20L PoC grant, up to ₹50L commercial debt).
   - MSME Udyam Registration (`udyamregistration.gov.in`): 19-character identifier anatomy (`^UDYAM-[A-Z]{2}-[0-9]{2}-[0-9]{7}$`).
   - Composite Classification Criteria: Notification S.O. 2119(E) (Micro, Small, Medium investment and turnover thresholds).
   - Automated backend synchronization with CBDT (ITR data) and GSTN (turnover net of exports).
   - PMEGP subsidy frameworks (15% to 35% margin money) and CGTMSE collateral-free credit guarantees up to ₹5 Crore.

2. **[GSTN, NIC e-Invoice & e-Way Bill (`sectoral/gstn_einvoice_ewaybill.md`)](./sectoral/gstn_einvoice_ewaybill.md)**
   - GSTN GSTR-1, GSTR-3B, GSTR-9 returns architecture and taxpayer search APIs via GSP/ASP gateways.
   - NIC e-Invoice System (Rule 48(4) CGST Rules): JSON Schema v1.1.
   - SHA-256 Invoice Reference Number (IRN) hash algorithm: 64-character hex $\text{SHA-256}(\text{SupplierGSTIN} + \text{FinYear} + \text{DocType} + \text{DocNum})$.
   - Signed QR Code verification: 9-parameter compact JWT verification via NIC public X.509 certificate.
   - e-Way Bill System (Rule 138): Part A/Part B structure, validity protocol (200 km/day normal cargo, 20 km/day ODC cargo).

3. **[FSSAI FoSCoS Standards (`sectoral/fssai_standards.md`)](./sectoral/fssai_standards.md)**
   - Food Safety Compliance System (FoSCoS - `foscos.fssai.gov.in`) under FSS Act 2006.
   - 14-Digit FSSAI License & Registration anatomy: Category flag, State code, Year, Authority code, Serial number.
   - Licensing thresholds: Basic Registration ($\le \text{₹12L}$), State License ($\le \text{₹20Cr}$), Central License ($> \text{₹20Cr}$).
   - Color-coded Food Safety Display Boards (FSDB) and Schedule 4 sanitary audits.

4. **[Manufacturing, Trade & Electronics Standards (`sectoral/manufacturing_trade.md`)](./sectoral/manufacturing_trade.md)**
   - Ministry of Textiles Schemes: PM MITRA (7 mega parks, 5F vision), PLI for Textiles (₹10,683 Cr outlay), SAMARTH biometric skilling, Texprocil export standards (OEKO-TEX, GOTS).
   - Foreign Trade (DGFT) & Customs: 10-digit PAN-based Importer-Exporter Code (IEC), ICEGATE Customs EDI flat-file message formats, 8-digit ITC-HS classification codes.
   - MeitY Electronics Schemes: SPECS (25% capex incentive), PLI for Large Scale Electronics, Bureau of Indian Standards (BIS) Compulsory Registration Scheme (CRS) safety standards (IS 13252, IS 16046, IS 616).

---

## 3. Open-Access Platforms, Telemetry & National Libraries (`open_access/`)

Public scientific portals, earth observation data clearinghouses, planetary telemetry archives, and sovereign computing grants:

1. **[ISRO Open Platforms & Telemetry (`open_access/isro_platforms.md`)](./open_access/isro_platforms.md)**
   - Bhuvan (`bhuvan.nrsc.gov.in`): OGC services (WMS, WFS, WMTS), LISS-III, LISS-IV, Cartosat DEM (10m/30m).
   - Bhoonidhi (`bhoonidhi.nrsc.gov.in`): Multi-mission satellite data portal (Resourcesat, Oceansat, RISAT SAR, EOS).
   - ISSDC Science Data Archive (`issdc.gov.in`): Planetary telemetry archives for Chandrayaan-1/2/3, Aditya-L1, AstroSat, and Mangalyaan in NASA PDS3/PDS4 formats.
   - MOSDAC (`mosdac.gov.in`), VEDAS (`vedas.sac.gov.in`), and IIRS Open Learning remote sensing courseware.

2. **[DRDO Open Archives & Defense Standards (`open_access/drdo_archives.md`)](./open_access/drdo_archives.md)**
   - DESIDOC (`publications.drdo.gov.in`): Open-access Defence Science Journal (DSJ), DRDO Technical Monographs, Technology Focus.
   - DRDO Technology Development Fund (TDF - `tdf.drdo.gov.in`): Up to ₹50 Crore defense innovation grants for Indian MSMEs/startups.
   - JSS 55555:2012: Joint Services Specification for Environmental Testing of Electronic & Electrical Equipment (17 standard defense environmental tests).

3. **[GoI Digital Platforms & Supercomputing (`open_access/goi_platforms_compute.md`)](./open_access/goi_platforms_compute.md)**
   - API Setu (`apisetu.gov.in`): OpenAPI 3.0 schemas, OAuth 2.0, mTLS.
   - DigiLocker (`digilocker.gov.in`): Document URI schema (`in.gov.<issuer>-<doc>-<id>`), XML-DSig signed documents.
   - Open Government Data (`data.gov.in`): CKAN REST API endpoints and public data catalogs.
   - Bhashini (`bhashini.gov.in`): Unified inference pipeline API for ASR, NMT, TTS, OCR across 22 scheduled Indian languages.
   - Sovereign Supercomputing: IndiaAI Mission 10,000+ GPU portal, AIRAWAT AI supercomputer at C-DAC Pune (8.5 PFLOPS sustained).

4. **[National Academic Libraries & Repositories (`open_access/national_libraries.md`)](./open_access/national_libraries.md)**
   - National Digital Library of India (NDLI - IIT Kharagpur, `ndl.iitkgp.ac.in`): 100M+ digitized educational resources.
   - SWAYAM & NPTEL (`nptel.ac.in`): Curated computer science, operating systems, algorithms, cryptography lecture archives.
   - Shodhganga (`shodhganga.inflibnet.ac.in`): 500,000+ full-text doctoral dissertations from 600+ Indian universities.
   - National Library of India, Kolkata (`nationallibrary.gov.in`): Heritage archives and historical Gazettes of India.

---

## 4. Systems Manuals & Primary References (`resources/` & `references/`)

Engineering references, coding standards, RFC protocols, OWASP threat matrices, and Model Context Protocol catalogs:

1. **[High-Assurance Systems C Manuals (`resources/systems_manuals.md`)](./resources/systems_manuals.md)**
   - Beej's Guide to Network Programming & Beej's Guide to C Programming.
   - Linux Kernel Module Programming Guide (LKMPG) & kernel documentation.
   - Operating Systems: Three Easy Pieces (OSTEP) concurrency and Write-Ahead Logging (WAL) crash consistency.
   - SEI CERT C Coding Standard & MISRA C:2012/2023 rule compliance checklists.
   - High-assurance reference architectures: seL4 microkernel formal proofs, Musl libc, OpenBSD memory primitives (`strlcpy`, `explicit_bzero`, `reallocarray`), BearSSL constant-time cryptography, and SQLite zero-heap VDBE & WAL.

2. **[Regulatory & Wire Protocol References (`references/regulatory_and_wire_references.md`)](./references/regulatory_and_wire_references.md)**
   - Primary Gazette notifications, official circular IDs, and statutory links.
   - Wire specifications: NPCI UPI 2.0 XML schemas, UIDAI Aadhaar Auth 2.5 schemas, ISO 8583 / ISO 20022 message layouts, Zerodha Kite Connect ticker framing.
   - Key RFCs: RFC 5424 (Syslog), RFC 5905 (NTPv4), RFC 7519 (JWT), RFC 8446 (TLS 1.3).
   - Curated Model Context Protocol (MCP) server directory (`filesystem`, `fetch`, `git`, `sqlite`, `memory`).

3. **[OWASP API Security Top 10 Master Matrix (`references/owasp_api_security_matrix.md`)](./references/owasp_api_security_matrix.md)**
   - Exhaustive penetration testing and defensive engineering matrix mapping the OWASP API Security Top 10 (2023) directly to Indian DPI and banking wire protocols:
     - **API1:2023 BOLA**: UIDAI VID/Aadhaar parameter substitution and UPI VPA tampering defense.
     - **API2:2023 Broken Authentication**: Replay protection via microsecond timestamping in AES-256-GCM AAD and device trust tokens.
     - **API3:2023 Broken Object Property Level Authorization**: e-KYC demographic exposure boundaries and PAN masking.
     - **API4:2023 Unrestricted Resource Consumption**: Zero-heap XML/JSON parsers with strict recursion depth and allocation ceilings.
     - **API5:2023 BFLA**: Role-based routing controls on administrative and settlement endpoints.
     - **API6:2023 Unrestricted Access to Sensitive Business Flows**: Anti-scraping and velocity throttling on PAN/VPA verification APIs.
     - **API7:2023 SSRF**: Whitelisted callback gatekeeper for UPI payment status webhooks.
     - **API8:2023 Security Misconfiguration**: Strict compiler hardening flags and removal of debug ports.
     - **API9:2023 Improper Inventory Management**: Deprecation and strict retirement of legacy API versions.
     - **API10:2023 Unsafe Consumption of APIs**: Defensive parsing of upstream banking switch responses.

---

## 5. Foundational Systems C Engineering Guides (Workspace Root)

Hardened systems programming patterns written strictly in standard C99/C11:

1. **[01_hardened_memory_safety.md](./01_hardened_memory_safety.md)**: Arena Allocation pattern (zero runtime `malloc`/`free`), length-prefixed bounded `ByteSlice` primitives, overflow checks, compiler hardening flags.
2. **[02_network_and_raw_sockets.md](./02_network_and_raw_sockets.md)**: Non-blocking I/O event loops with Linux `epoll`, raw packet sniffing with `AF_PACKET`, Generic Netlink (`AF_NETLINK` & `nl80211`).
3. **[03_hardware_and_embedded_c.md](./03_hardware_and_embedded_c.md)**: Non-blocking USB transfers (`libusb-1.0`), AT command FSMs for cellular modems (Huawei E3372h), MMIO registers, kernel modules with Kbuild.
4. **[04_pure_c_ai_and_tensors.md](./04_pure_c_ai_and_tensors.md)**: Contiguous row-major tensors, cache-friendly `GEMM`, AVX2 SIMD vectorization, zero-allocation transformer forward passes.
5. **[05_build_system_and_toolchain.md](./05_build_system_and_toolchain.md)**: Hardened `Makefile` template, static analysis (`cppcheck`, `scan-build`, `gcc -fanalyzer`), profiling with `perf` and `valgrind`.

---

## 6. Pure C Production Engines & Systems Core Implementation Index

The repository houses fully implemented, zero-placeholder, compilable C11 libraries and engines under `include/` and `src/`:

### 6.1 Systems Core & Power-Safe Persistence
* **Headers**: `include/sys_core.h`, `include/sys_wal.h`, `include/dongle_safety.h`
* **Sources**: `src/sys_core.c`, `src/sys_wal.c`
* **Key Primitives**:
  - `Arena`, `arena_init()`, `arena_alloc()`, `arena_alloc_zero()`, `arena_temp_begin()`, `arena_temp_end()`, `arena_reset()`: Zero-heap monotonic bump-pointer arena with 64-byte AVX-512 alignment and integer overflow checks.
  - `ByteSlice`, `byte_slice_from_raw()`, `byte_slice_sub()`, `byte_slice_equals_constant_time()`, `byte_slice_trim_whitespace()`: Length-prefixed bounds-checked byte slices preventing buffer overruns.
  - `RingBuffer`, `ring_buffer_init()`, `ring_buffer_push()`, `ring_buffer_pop()`, `ring_buffer_reserve_write()`: Lock-free SPSC circular ring buffer with cache-line alignment eliminating false sharing.
  - `atomic_write_rename()`: Crash-resilient file persistence via temp file write, `fsync(fd)`, atomic `rename()`, and parent directory `fsync(dir_fd)` for 24/7 battery-less host operation.
  - `Wal`, `wal_create()`, `wal_open()`, `wal_append()`, `wal_recover()`, `wal_checkpoint_truncate()`: Checksummed Write-Ahead Logging (`WAL1` magic) with CRC-32 and Fletcher-32 checksums, monotonic LSN sequencing, and torn-write auto-recovery.
  - `dongle_is_safe_at_command()`, `dongle_is_safe_path()`: Runtime assertion guards protecting Huawei E3372h flash memory and rejecting prohibited raw MTD access or flashing commands (`AT^GODLOAD`, `AT^NVWREX`).

### 6.2 Indian Digital Public Infrastructure (DPI) & Identity Engines
* **Headers**: `include/dpi_identity.h`, `include/kite_ticker.h`
* **Sources**: `src/dpi_identity.c`, `src/kite_ticker.c`
* **Key Primitives**:
  - `verhoeff_validate()`, `verhoeff_compute_check_digit()`: Pure C Dihedral group $D_5$ check-digit engine detecting 100% of single-digit substitutions and adjacent transpositions.
  - `aadhaar_qr_parse_delimiters()`, `aadhaar_qr_extract_demographics()`: Offline UIDAI Secure QR Code parser bounding delimiter splits to 15 chunks to preserve embedded JPEG-2000 photographs and RSA-2048 trailer signatures.
  - `uidai_encrypt_pid_block()`, `uidai_decrypt_pid_block()`: UIDAI Auth 2.5 PID block AES-256-GCM encryption with ISO 8601 timestamp AAD derivation and RSA-2048 OAEP session key wrapping.
  - `pan_validate_format()`, `pan_verify_name_initial()`: CBDT 10-character PAN syntax validation, 4th character legal entity classification (`P`, `C`, `H`, `F`, `T`, `G`), and 5th character surname matching.
  - `protean_opv_serialize_request()`, `protean_opv_parse_response()`: Protean (TIN-NSDL) Online PAN Verification REST API JSON encoder/parser.
  - `rebit_consent_transition()`, `rebit_compute_shared_secret()`, `rebit_derive_session_key()`, `rebit_encrypt_fi_payload()`: ReBIT Account Aggregator 7-state deterministic consent FSM, X25519 ECDH key exchange, and HKDF-SHA256 session key derivation.
  - `nach_validate_umrn()`, `nach_serialize_pain009()`: NPCI NACH 20-character UMRN syntax validator and `pain.009` mandate initiation serializer.
  - `bbps_validate_txn_id()`, `bbps_serialize_bill_fetch_request()`, `bbps_parse_bill_fetch_response()`, `bbps_serialize_bill_pay_request()`: Bharat Bill Payment System central switch schemas.
  - `kite_compute_checksum()`, `kite_generate_auth_checksum()`: Zerodha Kite Connect v3 REST API SHA-256 handshake checksum generator.
  - `kite_ticker_parse_frame()`, `kite_parse_binary_packet()`, `kite_get_divisor()`: Zero-allocation high-frequency binary WebSocket ticker parser unpacking 8B LTP, 28B/32B Index, 44B Quote, and 184B Full packets (with 10-level depth) using hardware `movbe` big-endian instructions.

### 6.3 Native Payments Switches & Financial Messaging
* **Headers**: `include/upi_switch.h`, `include/payments_iso.h`
* **Sources**: `src/upi_switch.c`, `src/payments_iso.c`
* **Key Primitives**:
  - `upi_validate_txn_id()`, `upi_generate_txn_id()`: Strict 35-character alphanumeric transaction ID validator and random generator.
  - `upi_generate_trust_token()`, `upi_sign_trust_token()`, `upi_verify_trust_token()`: NPCI UPI 2.0 cryptographic trust block synthesizer with 16-byte random salt and RSA-2048/SHA-256 digital signature engine.
  - `upi_hsm_session_init()`, `upi_hsm_load_key()`, `upi_hsm_sign_digest()`: 8-slot software HSM key isolation session manager.
  - `upi_serialize_reqpay()`, `upi_parse_resppay()`: `<upi:ReqPay>` XML serializer and zero-copy `<upi:RespPay>` parser.
  - `upi_fsm_init()`, `upi_fsm_transition()`: 11-state non-blocking asynchronous UPI payment FSM handling immediate HTTP 200 ACK/NAK and decoupled callback processing.
  - `iso8583_parse()`, `iso8583_pack()`, `bcd_encode()`, `bcd_decode()`: Zero-heap financial ISO 8583 engine with primary/secondary bitmaps, packed BCD amounts/dates/STAN, and LLVAR/LLLVAR variable length slicing.
  - `iso20022_parse_pacs008()`, `iso20022_parse_pacs002()`, `iso20022_serialize_pacs002()`, `iso20022_parse_pain001()`, `iso20022_parse_camt053()`: Zero-copy bounded slice ISO 20022 XML engine.
  - `rupay_bertlv_parse()`, `rupay_turnstile_verify_and_debit()`: RuPay qSPARC BER-TLV parser and electronic purse offline transit debit engine.
  - `rupay_base1_format_auth_request()`, `rupay_base2_format_tdr()`, `rupay_base2_validate_batch()`, `rupay_calculate_interchange()`: RuPay Base I authorization and Base II clearing batch structures (FHR, BHR, TDR, BTR, FTR exact 200-byte records) and interchange calculator.

### 6.4 SOC Telemetry & Security Auditing
* **Headers**: `include/soc_telemetry.h`
* **Sources**: `src/soc_telemetry.c`
* **Key Primitives**:
  - `syslog_calc_pri()`, `syslog_format_rfc5424()`, `rfc5424_format_syslog()`: Pure C RFC 5424 structured syslog emitter with microsecond ISO 8601 timestamps and structured data parameter validation.
  - `syslog_emit_udp()`, `syslog_emit_file()`: Unbuffered network and crash-resilient local logging transports.
  - `auditd_parse_event()`, `auditd_parse_record_details()`, `auditd_hex_decode()`: Linux auditd log event parser and hex string decoder.
  - `auditd_detect_anomaly()`, `auditd_check_anomalies()`: Real-time security anomaly detector identifying unauthorized access, hardware flash tampering (`/dev/mtd*`), execution from temporary directories (`/tmp`, `/dev/shm`), and privilege escalation.
  - `auditd_netlink_open_readlog()`, `auditd_netlink_poll_event()`: Non-blocking Generic Netlink socket subscriber for live kernel audit streams (`AUDIT_NLGRP_READLOG`).

---

## 7. Master 63-Feature Cross-Reference Matrix

Complete traceability mapping of all 63 features across specifications, implementations, and test suites:

| # | Feature Name | Milestone | Req | Category | Primary Specification | C Header / Implementation | Verification Test Suite |
|---|--------------|-----------|-----|----------|-----------------------|---------------------------|-------------------------|
| 1 | Epistemic Research Pipeline | M1 | R1 | Governance | `knowledge_base/README.md` | `include/sys_core.h` | `tests/test_sys_core.c` |
| 2 | Anti-Superficiality Standard | M1 | R1 | Governance | `knowledge_base/README.md` | Makefile `-Wall -Wextra -Werror` | `make sast`, `make check` |
| 3 | Execution Governance Rules | M1 | R1 | Governance | `knowledge_base/README.md` | Clean error returns (`SysCoreStatus`) | `tests/e2e/tier2_boundary.c` |
| 4 | Portable Skill Specification | M1 | R1 | Agent Arch | `.agents/skills/*/SKILL.md` | Skill schema contracts | Manual & agent validation |
| 5 | Inter-Agent Messaging Protocols | M1 | R1 | Agent Arch | `.agents/teamwork/` | Formatted coordination files | Teamwork workflow audit |
| 6 | Zero-Heap Arena Allocator | M1 | R6 | Systems C | `01_hardened_memory_safety.md` | `sys_core.h` / `sys_core.c` | `tests/test_sys_core.c` |
| 7 | Bounded ByteSlice Primitives | M1 | R6 | Systems C | `01_hardened_memory_safety.md` | `sys_core.h` / `sys_core.c` | `tests/test_sys_core.c` |
| 8 | Lock-Free Ring Buffer | M1 | R6 | Systems C | `01_hardened_memory_safety.md` | `sys_core.h` / `sys_core.c` | `tests/test_sys_core.c` |
| 9 | Power-Safe Atomic Persistence | M1 | R6 | Systems C | `01_hardened_memory_safety.md` | `sys_core.h` / `sys_core.c` | `tests/test_sys_core.c` |
| 10 | Write-Ahead Logging (WAL) | M1 | R6 | Systems C | `01_hardened_memory_safety.md` | `sys_wal.h` / `sys_wal.c` | `tests/test_sys_core.c` |
| 11 | Hardened Compiler Toolchain | M1 | R6 | Systems C | `05_build_system_and_toolchain.md` | `Makefile` | Toolchain flag audit |
| 12 | Hardware Context & Dongle Safety | M1 | R6 | Systems C | `03_hardware_and_embedded_c.md` | `dongle_safety.h` | `make check-dongle-safety` |
| 13 | DPDP Act 2023 Statutory Matrix | M2 | R2 | Compliance | `statutory/dpdp_act_2023.md` | `include/sys_core.h` | `tests/stress/adversarial_m2_statutory.c` |
| 14 | DPDP Penalty Mitigation Framework | M2 | R2 | Compliance | `statutory/dpdp_act_2023.md` | `statutory/dpdp_act_2023.md` | Statutory compliance audit |
| 15 | CERT-In Incident Workflows | M2 | R2 | Compliance | `statutory/cert_in_directions.md`| `include/soc_telemetry.h` | `tests/test_soc_telemetry.c` |
| 16 | CERT-In Audit Log Retention | M2 | R2 | Compliance | `statutory/cert_in_directions.md`| `include/soc_telemetry.h` | `tests/test_soc_telemetry.c` |
| 17 | CERT-In Precise Clock Sync | M2 | R2 | Compliance | `statutory/cert_in_directions.md`| `include/soc_telemetry.h` | `tests/test_soc_telemetry.c` |
| 18 | RBI Digital Payment Security | M2 | R2 | Compliance | `statutory/rbi_payment_directives.md`| `include/upi_switch.h` | `tests/e2e/tier4_application.c` |
| 19 | RBI Card-on-File Tokenisation (CoFT)| M2 | R2 | Compliance | `statutory/rbi_payment_directives.md`| `include/dpi_identity.h` | `tests/test_dpi_identity.c` |
| 20 | RBI Payment Data Localization | M2 | R2 | Compliance | `statutory/rbi_payment_directives.md`| Local storage & WAL | Data path audit |
| 21 | Global Compliance Matrices | M2 | R2 | Compliance | `statutory/global_matrices.md` | `statutory/global_matrices.md` | Control cross-audit |
| 22 | Health Data Standards | M2 | R2 | Compliance | `statutory/global_matrices.md` | `statutory/global_matrices.md` | Health framework audit |
| 23 | Startup India & MSME Schemes | M2 | R3 | Sectoral | `sectoral/startup_msme_schemes.md` | `sectoral/startup_msme_schemes.md` | Sectoral schema check |
| 24 | GSTN Filing & API Schemas | M2 | R3 | Sectoral | `sectoral/gstn_einvoice_ewaybill.md`| `sectoral/gstn_einvoice_ewaybill.md`| API contract check |
| 25 | NIC e-Invoice & IRN System | M2 | R3 | Sectoral | `sectoral/gstn_einvoice_ewaybill.md`| `src/dpi_identity.c` (SHA-256) | E2E oracle test |
| 26 | e-Way Bill Protocols | M2 | R3 | Sectoral | `sectoral/gstn_einvoice_ewaybill.md`| `sectoral/gstn_einvoice_ewaybill.md`| Distance-validity check |
| 27 | FSSAI FoSCoS Standards | M2 | R3 | Sectoral | `sectoral/fssai_standards.md` | `sectoral/fssai_standards.md` | 14-digit license regex |
| 28 | Sectoral Manufacturing & Trade | M2 | R3 | Sectoral | `sectoral/manufacturing_trade.md` | `sectoral/manufacturing_trade.md` | Trade code check |
| 29 | Open-Access Systems Manuals | M2 | R8 | Open Access | `resources/systems_manuals.md` | Systems guide links | Link audit |
| 30 | ISRO Open Platforms & Telemetry | M2 | R8 | Open Access | `open_access/isro_platforms.md` | OGC / PDS3 / PDS4 specs | Endpoint catalog check |
| 31 | DRDO Open Archives & Defense | M2 | R8 | Open Access | `open_access/drdo_archives.md` | JSS 55555 standards | Environmental specs check |
| 32 | GoI Digital Platforms & Compute | M2 | R8 | Open Access | `open_access/goi_platforms_compute.md`| OpenAPI / Bhashini / IndiaAI | Grant guidelines check |
| 33 | Free National Academic Libraries | M2 | R8 | Open Access | `open_access/national_libraries.md` | NDLI / NPTEL / Shodhganga | Library index check |
| 34 | UIDAI Auth 2.5 XML Protocol | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 35 | UIDAI AES-256-GCM PID Encryption| M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 36 | UIDAI RSA-2048 Skey Wrapping | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 37 | UIDAI PID HMAC Integrity | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 38 | UIDAI e-KYC 2.5 PII Protocol | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 39 | UIDAI Offline QR Code Parser | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 40 | Verhoeff Check-Digit Algorithm | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 41 | PAN Format & Regex Validation | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 42 | Protean (TIN-NSDL) OPV API | M3 | R4 | DPI Identity | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 43 | ReBIT Account Aggregator Framework| M3 | R4 | DPI FinTech | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 44 | NPCI NACH & BBPS Switch | M3 | R4 | DPI FinTech | `references/regulatory_and_wire_references.md`| `dpi_identity.h` / `dpi_identity.c` | `tests/test_dpi_identity.c` |
| 45 | Zerodha Kite REST Auth Checksum | M3 | R4 | DPI Trading | `references/regulatory_and_wire_references.md`| `kite_ticker.h` / `kite_ticker.c` | `tests/test_kite_ticker.c` |
| 46 | Kite Binary WebSocket Ticker | M3 | R4 | DPI Trading | `references/regulatory_and_wire_references.md`| `kite_ticker.h` / `kite_ticker.c` | `tests/test_kite_ticker.c` |
| 47 | NPCI UPI 2.0 Async Messaging | M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `upi_switch.h` / `upi_switch.c` | `tests/test_payments_iso.c` |
| 48 | NPCI UPI 2.0 ReqPay / RespPay | M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `upi_switch.h` / `upi_switch.c` | `tests/test_payments_iso.c` |
| 49 | UPI 2.0 35-Char Alphanumeric Txn| M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `upi_switch.h` / `upi_switch.c` | `tests/test_payments_iso.c` |
| 50 | UPI 2.0 Cryptographic Trust Block| M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `upi_switch.h` / `upi_switch.c` | `tests/test_payments_iso.c` |
| 51 | RuPay Switching & qSPARC Specs | M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `payments_iso.h` / `payments_iso.c` | `tests/test_payments_iso.c` |
| 52 | Pure C ISO 8583 Engine | M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `payments_iso.h` / `payments_iso.c` | `tests/test_payments_iso.c` |
| 53 | Pure C ISO 20022 Parser | M4 | R5 | Payments | `references/regulatory_and_wire_references.md`| `payments_iso.h` / `payments_iso.c` | `tests/test_payments_iso.c` |
| 54 | Automated SAST Test Harnesses | M5 | R7 | Security | `05_build_system_and_toolchain.md` | `Makefile` / `test_sast_verifier.c` | `make sast` |
| 55 | Dynamic Sanitizer Verification | M5 | R7 | Security | `05_build_system_and_toolchain.md` | `Makefile` | `make sanitize` |
| 56 | Penetration Testing & OWASP API | M5 | R7 | Security | `references/owasp_api_security_matrix.md`| OWASP Test Profiles | API Security audit |
| 57 | Pure C RFC 5424 Syslog Client | M5 | R7 | Security | `statutory/cert_in_directions.md`| `soc_telemetry.h` / `soc_telemetry.c` | `tests/test_soc_telemetry.c` |
| 58 | Pure C Linux Auditd Parser | M5 | R7 | Security | `statutory/cert_in_directions.md`| `soc_telemetry.h` / `soc_telemetry.c` | `tests/test_soc_telemetry.c` |
| 59 | Universal Bootstrap Script | M6 | R9 | Setup & Sync | `ORIGINAL_REQUEST.md` (R9) | `bootstrap.sh` | Fresh machine execution |
| 60 | Git Repository Initialization | M6 | R9 | Setup & Sync | `ORIGINAL_REQUEST.md` (R9) | `.git/`, `.gitignore` | `git status` clean |
| 61 | Memory Architecture & GEMINI Sync| M6 | R9 | Setup & Sync | `ORIGINAL_REQUEST.md` (R9) | `knowledge_base/README.md`, `MEMORY.md`, `GEMINI.md` | Explorer verification |
| 62 | Full E2E Test Suite Execution | M7 | Dual Track | Final Pass | `TEST_INFRA.md`, `TEST_READY.md` | `tests/e2e/test_runner.c` | `./bin/e2e_test_runner --all` |
| 63 | Adversarial Coverage Hardening | M7 | Dual Track | Final Pass | `TEST_INFRA.md` | `tests/stress/*` | `make stress-tests` |

---

## 8. Web Automation, Stealth Anti-Bot & Deterministic Interaction Caching (`web_automation/`)

An autonomous systems engineering and research subsystem enabling AI agents (AGY, Gemini, Antigravity) to browse the web, extract data, perform shopping, and interact with complex web applications deterministically with zero repetitive learning and $\ge 99\%$ token credit minimization:

1. **[Web Automation Module Index (`web_automation/README.md`)](./web_automation/README.md)**
   - Complete 4-Stage Epistemic pipeline governance, master feature inventory, and quality gate commands.
2. **[Methodology Audit & Anti-Bot Research (`web_automation/RESEARCH_REPORT.md`)](./web_automation/RESEARCH_REPORT.md)**
   - Empirical evaluation of Google Chrome for Testing (v158), CDP runtime flags, Cloudflare Turnstile, DataDome, and Akamai evasion.
   - Analysis of 7 stealth leaks (User-Agent vs `Sec-CH-UA` mismatch, SwiftShader GPU fallback, CDP console traps, and decoupled MCP automation leaks).
3. **[Hardened Runtime Architecture (`web_automation/ARCHITECTURE.md`)](./web_automation/ARCHITECTURE.md)**
   - Multi-tier operational model (Tier 0 direct extraction, Tier 1 pure C11 deterministic action cache, Tier 2 unified stealth browser).
   - 4-Tier selector resilience hierarchy (`ID/data-attr` -> `ARIA role/label` -> `contextual CSS` -> `XPath`).
   - Non-bypassable Golden Boundary Checkout Safety Gate before financial or irreversible transactions.
4. **[Token Minimization Economics (`web_automation/TOKEN_OPTIMIZATION.md`)](./web_automation/TOKEN_OPTIMIZATION.md)**
   - Mathematical proof and empirical verification of quadratic context expansion ($O(N^2)$) in naive multi-turn visual scraping.
   - Proof of constant $O(1)$ token overhead ($\sim 1,840$ tokens vs $\sim 814,000$ tokens, saving $\ge 99.4\%$ tokens) via cached action trees and zero-mouse tools (`ai-search`, `ai-fetch`).
5. **[Declarative Action Schemas (`web_automation/schemas/`)](./web_automation/schemas/)**
   - Formal JSON Schema ([`web_action_schema.json`](./web_automation/schemas/web_action_schema.json)) and YAML companion for site interaction caching.
6. **[Production E-Commerce Workflows (`web_automation/workflows/`)](./web_automation/workflows/)**
   - Live-verified Amazon shopping flow ([`ecommerce_amazon_search_cart.json`](./web_automation/workflows/ecommerce_amazon_search_cart.json)) mapping catalog search, PDP specs extraction, variant selection, smart-wagon modal dismissal, and cart subtotal verification.
7. **[Pure C11 Caching Engine (`web_automation/include/web_cache.h`)](./web_automation/include/web_cache.h)**
   - Production C11 runtime with zero dynamic heap allocations on hot paths via monotonic bump-pointer [`Arena`](./web_automation/include/web_cache.h), bounded [`ByteSlice`](./web_automation/include/web_cache.h), ext4 crash-safe atomic write-rename with parent directory `fsync`, and IEEE 802.3 CRC-32 integrity validation.

---

## 9. Zero-Latency Local Grep Index

All documentation in this directory is structured in pure Markdown and plaintext with standardized headers, tables, and code snippets, allowing instant sub-millisecond local retrieval via `grep` or `ripgrep`:

```bash
# Instant search across all statutory requirements
rg -i "breach notification" /home/randombro/knowledge_base/statutory/

# Instant search across sectoral tax and invoice schemas
rg -i "IRN" /home/randombro/knowledge_base/sectoral/

# Instant search across open space & defense platforms
rg -i "Chandrayaan" /home/randombro/knowledge_base/open_access/

# Instant search across systems C manuals and coding standards
rg -i "explicit_bzero" /home/randombro/knowledge_base/

# Instant search across OWASP API security matrices
rg -i "BOLA" /home/randombro/knowledge_base/references/
```

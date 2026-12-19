# OWASP API Security Top 10 (2023) Master Matrix: Indian DPI, Native Payments & FinTech Architecture

## Epistemic Grounding & Primary Authority
This standard establishes an exhaustive, production-grade penetration testing, threat modeling, and defensive verification matrix for Indian Digital Public Infrastructure (DPI) and native FinTech systems. It synthesizes the **OWASP API Security Top 10 (2023 Edition)** directly against sovereign Indian technical specifications, statutory circulars, and binary wire protocols:

1. **UIDAI Aadhaar Authentication & e-KYC 2.5 API Specifications**: UIDAI-TECH-AUTH-SPEC-2.5, Aadhaar Act 2016, and Regulations 2021.
2. **NPCI UPI 2.0 Specification & Procedural Guidelines**: Unified Payments Interface XML Schema `http://npci.org/upi/schema/` (ver="2.0").
3. **Zerodha Kite Connect v3 API & WebSocket Ticker Protocol**: Broker-API Architecture, SEBI Cybersecurity Framework (SEBI/HO/MIRSD/CIR/P/2018/147).
4. **ReBIT Account Aggregator (AA) Technical Specifications**: Reserve Bank Information Technology Pvt. Ltd. Financial Data Schemas (v1.1.2) & Sahamati Guidelines.
5. **NPCI RuPay Switching & ISO 8583 / ISO 20022 Financial Standards**: RuPay Dual-Interface qSPARC Technical Specification, ISO 8583:1987/1993, and ISO 20022 CBPR+ (`pacs.008`, `pacs.002`, `pain.001`, `camt.053`).
6. **Sovereign Statutory Acts**: Digital Personal Data Protection Act 2023 (DPDP Act, Act 22 of 2023), CERT-In Directions under Section 70B(6) (Order No. 20(3)/2022-CERT-In), and RBI Master Direction on Digital Payment Security Controls (RBI/2020-21/74).

---

## 1. Master OWASP API Security Top 10 (2023) Definitions

| OWASP API Category | Primary Weakness Description | Root Cause Mechanism | Severity in DPI / Payments |
|---|---|---|---|
| **API1:2023 Broken Object Level Authorization (BOLA)** | Object identifiers exposed in endpoints are accessed or manipulated without checking tenant/user ownership permissions. | Object references (`id`, `txn_id`, `uid`, `vpa`) trusted blindly from client input without server-side subject validation. | **CRITICAL** (Financial drain, massive PII leak) |
| **API2:2023 Broken Authentication** | Compromised authentication flows, forged credentials, missing signature verification, or brute-forceable tokens/keys. | Weak token generation, lack of cryptographic signature validation, missing device binding, lack of replay protection. | **CRITICAL** (Unauthorized banking switch access) |
| **API3:2023 Broken Object Property Level Authorization** | Unauthorized reading of sensitive object properties (Excessive Data Exposure) or mutation of protected properties (Mass Assignment). | Lack of response property filtering; binding client JSON/XML directly to data models without strict property allowlisting. | **HIGH** (Balance leakage, privilege override) |
| **API4:2023 Unrestricted Resource Consumption** | API lacks resource limits (rate limiting, payload size caps, CPU/memory bounds), enabling DoS or economic denial. | Unbounded XML/JSON parsing, missing concurrency throttles, unpaginated bulk queries, heavy crypto operations in hot paths. | **HIGH** (Payment switch outage, exchange freeze) |
| **API5:2023 Broken Function Level Authorization (BFLA)** | Hierarchical or administrative functions accessed by lower-privileged users by altering HTTP methods, paths, or parameters. | Relying solely on client UI hiding; missing server-side role-based access control (RBAC) on privileged endpoints. | **CRITICAL** (Unauthorized clearing, KYC re-keying) |
| **API6:2023 Unrestricted Access to Sensitive Business Flows** | Legitimate API endpoints abused at machine velocity to automate business logic without breaking syntax. | Absence of bot mitigation, lack of CAPTCHA/proof-of-work, no multi-dimensional velocity throttling, unmonitored scraping. | **HIGH** (VPA enumeration, order scalping, BIN attack) |
| **API7:2023 Server-Side Request Forgery (SSRF)** | API accepts client-supplied URLs and fetches remote resources without validating destination IP/domain against allowlists. | Blind HTTP client invocation using user-controlled callback URLs, webhook endpoints, or XML external entities. | **CRITICAL** (HSM metadata access, switch pivot) |
| **API8:2023 Security Misconfiguration** | Unhardened defaults, open CORS, exposed debug endpoints, verbose error stack traces, unpatched protocols, missing security headers. | Insecure framework defaults, missing security headers, lingering test APIs, unencrypted transport, permissive cross-origin policies. | **HIGH** (Session hijacking, infrastructure reconnaissance) |
| **API9:2023 Improper Inventory Management** | Lack of visibility into legacy, deprecated, or staging API versions ("shadow/zombie APIs") that lack current security patches. | Deployment of new versions without retiring legacy endpoints; unmapped sandbox/QA routes exposed on public interfaces. | **HIGH** (Bypassing AFA via legacy UPI 1.0 or Auth 1.6) |
| **API10:2023 Unsafe Consumption of APIs** | Blindly trusting data received from third-party APIs or upstream switches without sanitization or signature checks. | Implicit trust in integrated microservices, clearing networks, or vendor webhooks without defensive validation. | **CRITICAL** (Fake callback payment approval, buffer overflow) |

---

## 2. Exhaustive Cross-System DPI & FinTech Vulnerability Mapping

### 2.1 UIDAI Aadhaar Auth 2.5 & e-KYC 2.5 Architecture

```
+---------------------------------------------------------------------------------------------------+
|                                  UIDAI AUTH 2.5 PROTOCOL FLOW                                     |
+---------------------------------------------------------------------------------------------------+
|  Resident -> Registered Device (RD) -> AUA/KUA Server -> ASA Gateway -> UIDAI CIDR Switch         |
|  [Biometrics]   [PID Encrypted:        [Wraps Skey with  [Signs XML]     [Decrypts with HSM,      |
|                 AES-256-GCM + IV/AAD]   UIDAI RSA-2048]                   Verifies AAD Timestamp] |
+---------------------------------------------------------------------------------------------------+
```

#### Detailed Threat Breakdown by Category:

1. **API1:2023 BOLA**:
   - *Attack Vector*: Attacker alters the `<Auth uid="...">` attribute in the UIDAI Auth 2.5 envelope or swaps the 16-digit Virtual ID (VID) while keeping their own valid biometric cryptogram or OTP session.
   - *Vulnerability Mechanism*: In a multi-tenant AUA (Authentication User Agency) application, if the server fails to verify that the requesting tenant has legitimate legal consent and relationship with the specified Aadhaar number, an attacker can authenticate or verify arbitrary citizens.
   - *C Implementation Mapping*: `UidaiAuthEnvelope.uid` (in `include/dpi_identity.h`).
   - *Impact*: Identity theft, fraudulent KYC clearance, violation of DPDP Act 2023 Section 33.

2. **API2:2023 Broken Authentication**:
   - *Attack Vector*: **Biometric & PID Block Replay**. An attacker captures an encrypted PID block (`<Data type="X">`) from a network tap or compromised Registered Device (RD) Service and replays it in a new `<Auth>` request.
   - *Vulnerability Mechanism*: Failure to validate the timestamp binding in Additional Authenticated Data (AAD). In UIDAI Auth 2.5, the AES-256-GCM encryption requires a 16-byte AAD derived from the ISO 8601 timestamp string (`ts`, e.g., `2026-11-01T18:30:00`). If an AUA or CIDR node fails to verify that `ts` is within the mandatory $\pm 5\text{-minute}$ window synchronized against NPL/NIC stratum-1 clocks (CERT-In Mandate 1), the replayed PID block decrypts successfully without detection.
   - *C Implementation Mapping*: `uidai_encrypt_pid_block()` and `uidai_decrypt_pid_block()`.

3. **API3:2023 Broken Object Property Level Authorization**:
   - *Attack Vector*: **e-KYC Excessive Demographics Exposure**. An application requesting simple authentication (Yes/No response via Auth 2.5) manipulates the request to invoke e-KYC 2.5, extracting full demographic details.
   - *Vulnerability Mechanism*: If the backend fails to enforce property masking based on resident consent flags (`<Uses pi="n" pa="n">`), the decrypted `<KycRes>` XML leaks legal name, date of birth, complete care-of address, mobile hash, and raw JPEG-2000 facial photo (`UidaiQrDemographics.photo_raw`).

4. **API4:2023 Unrestricted Resource Consumption**:
   - *Attack Vector*: **Secure QR Code Decompression Bomb & Delimiter Smuggling**. An attacker submits a crafted high-density 2D QR payload that decompresses into multi-gigabyte null sequences, or contains fragmented `0xFF` byte delimiters.
   - *Vulnerability Mechanism*: High-density offline Aadhaar QR codes use zlib/gzip compression with `0xFF` byte separators across 15 fields. If the parser allocates dynamically or fails to cap decompression ratio, memory exhaustion (OOM) occurs. Smuggled `0xFF` delimiters within JPEG headers can prematurely terminate demographic parsing.
   - *C Implementation Mapping*: `aadhaar_qr_parse_delimiters()` with strict 15-delimiter bounds.

5. **API5:2023 Broken Function Level Authorization**:
   - *Attack Vector*: Sub-AUA invoking direct AUA certificate management or device provider onboarding endpoints.
   - *Vulnerability Mechanism*: AUA management gateways that expose administrative endpoints (such as re-keying AUA digital signatures or whitelisting Device Provider IDs `<DeviceMeta dpId="...">`) without verifying master AUA privileges.

6. **API6:2023 Unrestricted Access to Sensitive Business Flows**:
   - *Attack Vector*: **Automated Resident Demographics Enumeration**. Attackers run high-velocity demographic verification bots (`<Uses pi="y" pa="n" bio="n">`) against Aadhaar numbers with guessed names and pincodes to confirm identity ownership.
   - *Vulnerability Mechanism*: Absence of CAPTCHA, IP reputation filtering, or per-Aadhaar velocity counters on public KYC portals.

7. **API7:2023 Server-Side Request Forgery (SSRF)**:
   - *Attack Vector*: **RD Service Callback Webhook Hijacking**. The client supplies a forged Registered Device callback URL (`http://169.254.169.254/latest/meta-data/` or internal HSM management port) during biometric capture initiation (`CAPTURE` intent).
   - *Vulnerability Mechanism*: The AUA client library blindly dispatches HTTP requests to the target port without validating loopback/intranet boundaries.

8. **API8:2023 Security Misconfiguration**:
   - *Attack Vector*: Cleartext transmission or legacy TLS 1.0/1.1 negotiation; verbose XML error responses returning internal HSM slot IDs, Oracle/PostgreSQL stack traces, or CIDR server node hostnames.

9. **API9:2023 Improper Inventory Management**:
   - *Attack Vector*: Exploiting deprecated Aadhaar Auth 1.6 / 2.0 endpoints that do not require Registered Device (RD Service) L0/L1 hardware cryptograms (`<DeviceMeta mc="..." dc="...">`), permitting software biometric spoofing.

10. **API10:2023 Unsafe Consumption of APIs**:
    - *Attack Vector*: AUA backend blindly parsing XML responses from ASA/CIDR gateways using vulnerable XML parsers susceptible to XML External Entity (XXE) injection or quadratic XML entity expansion attacks (`<!ENTITY xxe SYSTEM "file:///etc/passwd">`).

---

### 2.2 NPCI UPI 2.0 Switching Architecture

```
+---------------------------------------------------------------------------------------------------+
|                                  NPCI UPI 2.0 TRANSACTION LIFECYCLE                                |
+---------------------------------------------------------------------------------------------------+
|  Payer App -> Payer PSP -> NPCI Central Switch -> Payee PSP -> Beneficiary CBS                     |
|  [ReqPay:     [ReqPay:     [Dispatches HTTP 200    [Incoming    [Core Banking Credit;              |
|   Txn ID,      Signs Trust  Sync Ack; Enqueues      RespPay      Generates RRN;                     |
|   VPA, Creds]  Token HSM]   Async Callback]         Webhook]     Signs Response]                   |
+---------------------------------------------------------------------------------------------------+
```

#### Detailed Threat Breakdown by Category:

1. **API1:2023 BOLA**:
   - *Attack Vector*: Manipulating `<Txn id="...">` or `<CustRef>` (RRN) in `ReqChkTxn` (Transaction Status Inquiry) or `ReqPendingMsg` to view transactional details, amounts, and account numbers of unrelated banking customers.
   - *Vulnerability Mechanism*: The PSP switch accepts transaction query requests without verifying that the requesting authenticated user was the original remitter or payee of that specific 35-character transaction ID.
   - *C Implementation Mapping*: `upi_validate_txn_id()` (validating exactly 35 alphanumeric characters).

2. **API2:2023 Broken Authentication**:
   - *Attack Vector*: **Trust Token Forgery & Common Library (CL) Bypass**. Attackers alter payment parameters (such as increasing amount or changing payee VPA) and submit a forged or replayed SHA-256 trust token without valid RSA-2048 private key signature.
   - *Vulnerability Mechanism*: The UPI trust token concatenates `credType|txnId|appId|mobileNo|deviceId|payer|payee|amount|salt` and must be signed by the PSP's Hardware Security Module (HSM). If the acquiring switch validates only the HTTP TLS session and omits the internal cryptographic signature check on the trust token, unauthorized payments clear.
   - *C Implementation Mapping*: `upi_generate_trust_token()` and `upi_sign_trust_token()`.

3. **API3:2023 Broken Object Property Level Authorization**:
   - *Attack Vector*: **Privileged Parameter Injection & Balance Leakage**. Injecting privileged XML elements into `ReqPay` (e.g., `<RiskScores>`, `<Merchant category="exempt">`, or `<Ref url="...">`) to evade fraud risk scoring. In responses, `RespPay` leaking remitter's core banking balance (`<Bal amt="...">`) or IFSC/unmasked account numbers to untrusted third-party merchant apps.

4. **API4:2023 Unrestricted Resource Consumption**:
   - *Attack Vector*: **Asynchronous Callback Listener Flooding**. Flooding the PSP's decoupled callback endpoint with high volumes of fake `RespPay` XML payloads, consuming socket file descriptors and starving real transaction confirmations.
   - *Vulnerability Mechanism*: Lack of thread/memory bounds and missing IP whitelisting for NPCI switch ranges (`180.179.x.x`).
   - *C Implementation Mapping*: `UpiFsmContext` handling transitions from `UPI_STATE_AWAITING_CALLBACK` to `UPI_STATE_CALLBACK_RECEIVED`.

5. **API5:2023 Broken Function Level Authorization**:
   - *Attack Vector*: Regular merchant API keys invoking PSP-level reversal (`ReqReversal`), refund (`ReqRefund`), or mandate revocation (`ReqMandate`) endpoints intended exclusively for bank operations staff.

6. **API6:2023 Unrestricted Access to Sensitive Business Flows**:
   - *Attack Vector*: **VPA Probing & Resident Enumeration**. Automated bots querying `ReqValAdd` (Virtual Address Verification) with mobile numbers (`9876543210@upi`) to harvest legal full names of citizens across banks without making payments.
   - *Vulnerability Mechanism*: Unthrottled VPA lookup APIs returning beneficiary names without requiring a preliminary payment intent or CAPTCHA challenge.

7. **API7:2023 Server-Side Request Forgery (SSRF)**:
   - *Attack Vector*: **Callback URL Injection in Payment Initiation**. An attacker supplies a malicious `callbackUrl` or modifies the HTTP `Host` header in `ReqPay`, causing the payment gateway to dispatch internal transaction webhooks to `http://127.0.0.1:8080/admin/settle`.

8. **API8:2023 Security Misconfiguration**:
   - *Attack Vector*: Exposed test/staging switch simulators; debug flags enabled leaving plaintext MPINs or raw symmetric keys in application log files; clock drift exceeding CERT-In $\pm 5\text{-ms}$ tolerance causing transaction timestamp rejection.

9. **API9:2023 Improper Inventory Management**:
   - *Attack Vector*: Exposing unversioned UPI 1.0 XML endpoints lacking trust token verification and allowing unencrypted `<Creds>` transmission.

10. **API10:2023 Unsafe Consumption of APIs**:
    - *Attack Vector*: **Spoofed RespPay Callback Injection**. Merchant application blindly accepts incoming HTTP POST `RespPay` containing `result="SUCCESS"` from an unauthenticated caller without verifying the digital signature against NPCI public certificates, fulfilling orders without actual settlement.

---

### 2.3 Zerodha Kite Connect REST & WebSocket Ticker

```
+---------------------------------------------------------------------------------------------------+
|                                 ZERODHA KITE CONNECT DATA PIPELINE                                |
+---------------------------------------------------------------------------------------------------+
|  Client App -> HTTPS REST v3 Gateway -> Order Management System (OMS) -> Exchange (NSE/BSE)       |
|  [Checksum: SHA-256(api_key + request_token + api_secret)]                                        |
|                                                                                                   |
|  Client App <- Binary WebSocket Ticker (wss://ws.kite.trade) <- High-Frequency Feed Handler       |
|  [Binary Frames: 8B LTP / 28B Index / 44B Quote / 184B Full Quote with 120B Market Depth]        |
+---------------------------------------------------------------------------------------------------+
```

#### Detailed Threat Breakdown by Category:

1. **API1:2023 BOLA**:
   - *Attack Vector*: Manipulating `order_id` in `GET /orders/{order_id}` or `DELETE /orders/{order_id}` to view or cancel orders belonging to other brokerage accounts.
   - *Vulnerability Mechanism*: The OMS router uses sequential or guessable order identifiers without verifying that the `order_id` maps strictly to the authenticated `user_id` bound to the session token.

2. **API2:2023 Broken Authentication**:
   - *Attack Vector*: **Checksum Forgery & Token Hijacking**. Attackers calculate or forge the REST authentication checksum:
     $$\text{Checksum} = \text{SHA-256}(\text{api\_key} + \text{request\_token} + \text{api\_secret})$$
     If an application leaks the `request_token` via URL parameters or browser history, or uses predictable token generation, an attacker generates a persistent `access_token` valid for the entire trading day.
   - *C Implementation Mapping*: `kite_ticker.h` REST handshake functions.

3. **API3:2023 Broken Object Property Level Authorization**:
   - *Attack Vector*: **Margin & Order Parameter Tampering**. Placing an order via `POST /orders/regular` with injected hidden fields such as `disclosed_quantity=0`, `variety="amo"`, or overriding broker-calculated margin limits; excessive data exposure in `GET /user/profile` returning internal leverage multipliers and PAN numbers.

4. **API4:2023 Unrestricted Resource Consumption**:
   - *Attack Vector*: **Binary Ticker Frame Flood & Connection Exhaustion**. Flooding the WebSocket server with hundreds of simultaneous instrument subscriptions or intentionally sending malformed binary subscription frames to force CPU-intensive socket reconnections.
   - *C Implementation Mapping*: `kite_ticker.h` zero-allocation parser for 8-byte, 28-byte, 44-byte, and 184-byte packets.

5. **API5:2023 Broken Function Level Authorization**:
   - *Attack Vector*: Retail client invoking institutional direct-market-access (DMA) endpoints, placing bulk basket orders exceeding retail rate tiers, or accessing administrative broker risk management interfaces.

6. **API6:2023 Unrestricted Access to Sensitive Business Flows**:
   - *Attack Vector*: **Orderbook Latency Arbitrage & Spoofing**. Automated high-frequency trading bots executing rapid-fire place-and-cancel limit order loops in the 120-byte 10-level market depth (`KiteDepthLevel` order book) to induce artificial price movements.

7. **API7:2023 Server-Side Request Forgery (SSRF)**:
   - *Attack Vector*: **Postback Webhook Manipulation**. The trader configures a postback URL for order status updates pointing to cloud metadata services (`http://169.254.169.254/latest/meta-data/iam/`) or internal OMS administrative microservices.

8. **API8:2023 Security Misconfiguration**:
   - *Attack Vector*: Insecure WebSocket transport permitting unencrypted `ws://` connections; overly permissive CORS headers (`Access-Control-Allow-Origin: *`) on REST endpoints; caching of sensitive portfolio positions in browser/proxy caches.

9. **API9:2023 Improper Inventory Management**:
   - *Attack Vector*: Retaining legacy Kite REST v1/v2 endpoints that authenticate using plain API keys without SHA-256 checksum binding; orphaned sandbox endpoints connected to production OMS order matching.

10. **API10:2023 Unsafe Consumption of APIs**:
    - *Attack Vector*: Algorithmic trading client blindly unpacking incoming binary WebSocket frames without length bounds checking, leading to buffer overruns when an unexpected packet mode or corrupted frame size is received.
    - *C Implementation Mapping*: `KiteTradableQuote` packed struct alignment and big-endian `ntohl` parsing.

---

### 2.4 ReBIT Account Aggregator (AA) Ecosystem

```
+---------------------------------------------------------------------------------------------------+
|                                 REBIT ACCOUNT AGGREGATOR DATA FLOW                                |
+---------------------------------------------------------------------------------------------------+
|  Resident -> Consent Manager (AA) -> Financial Information Provider (FIP: Bank)                  |
|  [Authenticates 2FA; Signs Consent Artifact (JWS Detached Signature)]                            |
|                                                                                                   |
|  Financial Information User (FIU) <------------------------ FIP (Bank)                            |
|  [End-to-End Encrypted Data Delivery: X25519 ECDH Key Exchange + AES-256-GCM + Nonce Binding]     |
+---------------------------------------------------------------------------------------------------+
```

#### Detailed Threat Breakdown by Category:

1. **API1:2023 BOLA**:
   - *Attack Vector*: Modifying `consent_id` (UUIDv4) or `consent_handle` in `POST /FI/request` or `GET /Consent/{consentId}` to access financial statements of another citizen.
   - *Vulnerability Mechanism*: FIP or AA verifies the presence of an active consent artifact but fails to match the `fiu_id` and resident `customer_id` against the authenticated client certificate.
   - *C Implementation Mapping*: `RebitConsentArtefact.consent_id` (in `include/dpi_identity.h`).

2. **API2:2023 Broken Authentication**:
   - *Attack Vector*: **X25519 Key Exchange Hijacking & Low-Order Point Attack**. An attacker in the data path substitutes the ephemeral X25519 public key (`fip_public_key`) with an invalid or small-subgroup curve point (such as all zeros), or replays 32-byte nonces in the HKDF-SHA256 session key derivation.
   - *Vulnerability Mechanism*: Missing low-order point validation and lack of mutual TLS authentication between FIU and FIP.
   - *C Implementation Mapping*: `rebit_compute_shared_secret()` (strictly rejecting identity/low-order point) and `rebit_derive_session_key()`.

3. **API3:2023 Broken Object Property Level Authorization**:
   - *Attack Vector*: **Consent Scope & FI Type Expansion**. An FIU crafts a consent request specifying only deposit accounts (`REBIT_FI_MASK_DEPOSIT`), but tampers with the bitmask during transmission to include mutual funds, equities, and term deposits (`REBIT_FI_MASK_MUTUAL_FUNDS | REBIT_FI_MASK_EQUITIES`), or silently extends `data_life_value` and `date_range_to`.
   - *C Implementation Mapping*: `RebitConsentArtefact.fi_types_mask` validation against JWS signed artifact.

4. **API4:2023 Unrestricted Resource Consumption**:
   - *Attack Vector*: **Bulk Financial Data Download Flooding**. An FIU queries multi-year high-volume transaction histories across thousands of accounts using `REBIT_CONSENT_MODE_STREAM` without pagination, overwhelming FIP cryptographic coprocessors and database read replicas.

5. **API5:2023 Broken Function Level Authorization**:
   - *Attack Vector*: An FIU invoking AA registry management endpoints or attempting to force state transitions in the Consent FSM (`rebit_consent_transition()` from `REBIT_CONSENT_STATE_PAUSED` directly to `ACTIVE` without resident 2FA approval).

6. **API6:2023 Unrestricted Access to Sensitive Business Flows**:
   - *Attack Vector*: Mass automated consent creation targeting mobile numbers to phish users into approving recurring financial sharing; automated scraping of FIP bank account discovery APIs.

7. **API7:2023 Server-Side Request Forgery (SSRF)**:
   - *Attack Vector*: Manipulating the `Callback-URL` property in consent request payloads (`POST /Consent`), causing the AA server to deliver consent notifications or cryptographic keys to internal cloud hosts.

8. **API8:2023 Security Misconfiguration**:
   - *Attack Vector*: Missing mTLS certificate pinning; allowing JWT tokens signed with `alg: "none"`; verbose JSON errors exposing internal database connection pools.

9. **API9:2023 Improper Inventory Management**:
   - *Attack Vector*: Maintaining legacy Draft 0.9 ReBIT AA schemas that lacked X25519 key encapsulation and utilized unauthenticated AES-CBC ciphers.

10. **API10:2023 Unsafe Consumption of APIs**:
    - *Attack Vector*: FIU analytics engine blindly ingesting decrypted JSON/XML financial statements from FIPs without input validation, resulting in Cross-Site Scripting (XSS) or SQL injection in banking backoffices.

---

### 2.5 RuPay Switching & ISO 8583 / ISO 20022 Financial Protocols

```
+---------------------------------------------------------------------------------------------------+
|                                 RUPAY & ISO 8583 SWITCHING ARCHITECTURE                           |
+---------------------------------------------------------------------------------------------------+
|  POS / ATM Terminal -> Acquiring Switch -> NPCI RuPay Switch -> Issuing Bank Host                 |
|  [ISO 8583 Wire: 4B MTI + 8B Primary Bitmap + 8B Secondary Bitmap + DE 1-128 Packed BCD]           |
|                                                                                                   |
|  Transit Gate (qSPARC Chip) -----------------------------> Offline Turnstile Debit                |
|  [BER-TLV DF01 Balance + 9F26 Application Cryptogram + 9F36 Counter + 9F37 Unpredictable Number]    |
+---------------------------------------------------------------------------------------------------+
```

#### Detailed Threat Breakdown by Category:

1. **API1:2023 BOLA**:
   - *Attack Vector*: Manipulating DE 2 (Primary Account Number) or DE 102/103 (Account Identification 1/2) in balance inquiry (`0100` / DE 3 = `30xxxx`) across multi-tenant acquiring switches to view account balances of arbitrary cardholders.
   - *C Implementation Mapping*: `Iso8583Message.fields[2]` and `fields[102]`.

2. **API2:2023 Broken Authentication**:
   - *Attack Vector*: **PIN Block Tampering & Replay in DE 52**. Replaying captured ANSI X9.8 Format 0 PIN blocks without DUKPT (Derived Unique Key Per Transaction) key derivation, or spoofing Message Authentication Codes (MAC) in DE 64/128 due to weak or static DES/3DES keys.
   - *Vulnerability Mechanism*: Failure of the switch to verify MACs on every financial message (`0200`) and failure to check the System Trace Audit Number (STAN - DE 11) for monotonicity.
   - *C Implementation Mapping*: `payments_iso.h` ISO 8583 wire packer and parser.

3. **API3:2023 Broken Object Property Level Authorization**:
   - *Attack Vector*: **Raw PAN Storage & Private Data Field Injection**. Settling transactions with unmasked PANs (violating RBI CoFT directive and PCI-DSS Req 3.4); injecting reserved private-use fields (DE 48, DE 60, DE 62) to override merchant interchange fees.

4. **API4:2023 Unrestricted Resource Consumption**:
   - *Attack Vector*: **LLLVAR Length Amplification & Bit Bomb**. Sending malformed packets claiming 999 bytes in LLLVAR length prefixes with truncated wire payloads, causing switch socket reading loops to hang waiting for bytes; flooding Base II clearing batch files with uncompressed records.
   - *C Implementation Mapping*: `iso8583_parse()` bounded buffer slicing.

5. **API5:2023 Broken Function Level Authorization**:
   - *Attack Vector*: An acquiring terminal emitting network management MTI `0800` (Echo Test, Master Key Exchange, Cutover) or issuer fee adjustment MTI `0620` without cryptographic switch-level operator keys.

6. **API6:2023 Unrestricted Access to Sensitive Business Flows**:
   - *Attack Vector*: **Automated Card Number Brute-Forcing (BIN Attack)**. Iterating card numbers across a known Bank Identification Number (BIN) with sequential expiry dates using low-value e-commerce authorization requests (`0100`) to discover valid cards.

7. **API7:2023 Server-Side Request Forgery (SSRF)**:
   - *Attack Vector*: Manipulating switch network routing addresses in DE 93 (Transaction Destination Institution ID) or DE 94 (Originating Institution ID) to divert clearing traffic to rogue hosts.

8. **API8:2023 Security Misconfiguration**:
   - *Attack Vector*: Cleartext TCP socket transport without IPSec or TLS 1.3 tunneling; default vendor test keys (all `0x00`) left in HSM slots for DE 52 PIN encryption.

9. **API9:2023 Improper Inventory Management**:
   - *Attack Vector*: Running legacy ISO 8583:1987 message specifications alongside 1993 specifications, where the 1987 protocol lacks secondary bitmap security definitions.

10. **API10:2023 Unsafe Consumption of APIs**:
    - *Attack Vector*: Switch message broker blindly passing variable-length fields (LLVAR/LLLVAR) from upstream processors into fixed-size C buffers without length validation, causing buffer overruns and arbitrary memory corruption.

---

## 3. Penetration Testing & Burp Suite Profile Architecture

### 3.1 Burp Suite Active & Passive Scanner Configuration

To effectively audit Indian DPI and FinTech endpoints, standard web application scanners must be tailored for binary framing, custom XML namespaces, strict timestamp binding, and anti-lockout session rules.

```
+---------------------------------------------------------------------------------------------------+
|                               BURP SUITE SCANNER PROFILES FOR INDIAN DPI                           |
+---------------------------------------------------------------------------------------------------+
|  1. XML Attribute Insertion Points: <Txn id="...">, <Auth uid="...">, <Meta>, pacs.008 MsgId       |
|  2. Custom Delimiter Slicing: Pipe '|' (UPI Trust Token), 0xFF (Aadhaar QR), BCD nibbles (ISO)    |
|  3. Session Handling Rules: Auto-generate SHA-256 Checksums, RSA Signatures, Refresh Bearer Tokens |
|  4. Anti-Lockout Guards: Ceiling active scans to max 2 consecutive invalid PINs (RBI 3-try lock)   |
|  5. Passive Scanner Rules: Flag unmasked PANs (DE 2), unmasked Aadhaar, raw biometric minutiae    |
+---------------------------------------------------------------------------------------------------+
```

#### Custom Insertion Point Rules:
- **XML Tag & Attribute Slicing**: Enable scanning of all XML attributes (`<Txn id="...">`, `<Auth uid="...">`, `<Uses pi="...">`).
- **Pipe-Delimited Payload Slicing**: Configure insertion points on individual pipe-separated fields inside headers or parameters:
  `credType | txnId | appId | mobileNo | deviceId | payer | payee | amount | salt`
- **Binary Slices & Hex Streams**: Configure Burp Intruder / Scanner to inject into hexadecimal representations of packed BCD and BER-TLV values.

#### Anti-Lockout & Anti-Pollution Session Handling:
- Under RBI Master Direction Section 1.2, accounts lock permanently or require manual KYC reset after **3 consecutive incorrect authentication attempts** (e.g. UPI Error `U17` / `ZM`).
- *Burp Session Rule*: Active scanner payloads must NEVER mutate the MPIN or biometric cryptogram fields during parameter fuzzing. The scanner must mutate transaction IDs, VPAs, amounts, and headers while maintaining valid test credentials, or halt scanning of an account after 2 consecutive failed attempts.

---

### 3.2 Custom BCheck Rules for Indian DPI & Financial Systems

The following 5 production-grade BCheck definitions implement automated active and passive vulnerability checks specifically calibrated for Indian DPI protocols.

#### BCheck 1: NPCI UPI 2.0 Asynchronous Callback Injection & Trust Token Tampering
```bcheck
metadata:
    language: v1-beta
    name: "NPCI UPI 2.0 - Asynchronous Callback Injection & Trust Token Tampering"
    description: "Detects unvalidated callback webhooks, spoofed RespPay payloads, and missing RSA-2048 EVP trust token verification on UPI switch endpoints."
    author: "Enterprise Security Architecture"
    tags: "owasp-api", "upi", "fintech", "dpi", "npci"

given request then
    if {request.headers} matches "(?i)upi" or {request.body} matches "http://npci.org/upi/schema/" then
        # Vector 1: Test for unvalidated callback URL injection
        send request:
            replacing headers:
                "X-Callback-URL": "http://127.0.0.1:8080/internal/fake_resppay"
            replacing body:
                {regex_replace({request.body}, "(<Txn id=\")[^\"]*(\")", "$1TESTTXN99999999999999999999999999$2")}

        if {latest.response.status_code} is 200 and {latest.response.body} matches "<result>SUCCESS</result>" then
            report issue:
                severity: critical
                confidence: certain
                detail: `The endpoint accepted an unvalidated callback URL or processed an arbitrary transaction without validating the 35-character transaction ID and RSA-2048 signed trust token.`
                remediation: `Enforce strict 35-char alphanumeric validation via upi_validate_txn_id(), restrict callback dispatch exclusively to hardcoded NPCI switch IPs, and verify cryptographic trust tokens using upi_verify_trust_token().`
        end if
    end if
```

#### BCheck 2: UIDAI Aadhaar Auth 2.5 PID Block Replay & Timestamp Staleness
```bcheck
metadata:
    language: v1-beta
    name: "UIDAI Aadhaar 2.5 - PID Block Replay & Timestamp Staleness Vulnerability"
    description: "Verifies whether the AUA/ASA gateway accepts expired timestamps or replayed AES-256-GCM encrypted PID blocks lacking strict AAD binding."
    author: "Enterprise Security Architecture"
    tags: "owasp-api", "uidai", "aadhaar", "biometrics", "replay"

given request then
    if {request.body} matches "<Auth[\\s\\S]*xmlns=[\"']http://www.uidai.gov.in/authentication/uid-auth-request" then
        # Mutate the timestamp to 15 minutes in the past (outside the +/- 5-minute NPL/NIC synchronization window)
        send request:
            replacing body:
                {regex_replace({request.body}, "ts=\"[^\"]*\"", "ts=\"2020-01-01T00:00:00\"")}

        if {latest.response.status_code} is 200 and {latest.response.body} matches "ret=\"[yY]\"" then
            report issue:
                severity: critical
                confidence: certain
                detail: `The UIDAI Auth gateway accepted an authentication request with a stale timestamp (exceeding CERT-In 5-ms drift and UIDAI 5-minute window), indicating failure of AAD timestamp binding in AES-256-GCM decryption.`
                remediation: `Bind the ISO 8601 timestamp string strictly as Additional Authenticated Data (AAD) in uidai_decrypt_pid_block(), reject requests where timestamp drift exceeds +/- 300 seconds relative to NPL/NIC stratum-1 time, and maintain a rolling cache of used transaction IDs to defeat replay attacks.`
        end if
    end if
```

#### BCheck 3: ReBIT Account Aggregator Consent Artifact Tampering & Signature Bypass
```bcheck
metadata:
    language: v1-beta
    name: "ReBIT AA - Consent Scope Expansion & Missing JWS Signature Validation"
    description: "Detects if Financial Information Provider (FIP) accepts tampered consent parameters or missing JWS detached signatures."
    author: "Enterprise Security Architecture"
    tags: "owasp-api", "rebit", "account-aggregator", "consent", "sahamati"

given request then
    if {request.headers} matches "(?i)account-aggregator" or {request.url.path} matches "(?i)/FI/request" then
        # Attempt to expand FI type scope to include Equities and Bonds without valid resident JWS signature
        send request:
            replacing body:
                {regex_replace({request.body}, "(\"fiTypes\"\\s*:\\s*\\[)[^\\]]*(\\])", "$1\"DEPOSIT\",\"EQUITIES\",\"BONDS\"$2")}
            replacing headers:
                "x-jws-signature": "invalid.signature.bypass"

        if {latest.response.status_code} is 200 or {latest.response.body} matches "(?i)\"status\"\\s*:\\s*\"READY\"" then
            report issue:
                severity: critical
                confidence: certain
                detail: `The FIP or AA processed a financial data fetch request with altered consent scope and an invalid/bypassed JWS signature, violating the ReBIT AA specifications and DPDP Act 2023.`
                remediation: `Verify the JWS detached signature over the exact canonical JSON consent artifact prior to initiating financial data packaging. Ensure the Consent FSM enforces REBIT_CONSENT_STATE_ACTIVE and rejects unauthorized fiTypes bitmasks.`
        end if
    end if
```

#### BCheck 4: Zerodha Kite Connect Checksum Forgery & Token Leakage
```bcheck
metadata:
    language: v1-beta
    name: "Zerodha Kite Connect v3 - REST Checksum Bypass & Session Leakage"
    description: "Audits Kite Connect REST v3 session initiation for SHA-256 checksum bypass and access token exposure."
    author: "Enterprise Security Architecture"
    tags: "owasp-api", "kite", "zerodha", "trading", "brokerage"

given request then
    if {request.url.path} matches "/session/token" then
        # Submit an invalid SHA-256 checksum
        send request:
            replacing body:
                {regex_replace({request.body}, "checksum=[^&]*", "checksum=0000000000000000000000000000000000000000000000000000000000000000")}

        if {latest.response.status_code} is 200 and {latest.response.body} matches "\"access_token\"" then
            report issue:
                severity: critical
                confidence: certain
                detail: `The Kite Connect REST gateway generated an active trading access token despite an invalid SHA-256 checksum, allowing arbitrary session generation.`
                remediation: `Strictly compute and verify SHA-256(api_key + request_token + api_secret) in constant time. Terminate sessions after 5 minutes of inactivity as required by RBI/SEBI security guidelines.`
        end if
    end if
```

#### BCheck 5: RuPay / ISO 8583 MTI Spoofing & Packed BCD Length Overflow
```bcheck
metadata:
    language: v1-beta
    name: "ISO 8583 / RuPay - MTI Spoofing & LLLVAR Length Overflow"
    description: "Detects unauthorized financial response injection (MTI 0210) and buffer length overflow in LLLVAR parsing."
    author: "Enterprise Security Architecture"
    tags: "owasp-api", "iso8583", "rupay", "financial", "mti"

given request then
    if {request.body} matches "^(?:0100|0200)" then
        # Inject an MTI 0210 (Financial Response) with an oversized LLLVAR field
        send request:
            replacing body:
                {regex_replace({request.body}, "^(0[12]00)", "0210")}

        if {latest.response.status_code} is 200 or {latest.response.body} matches "^0210" then
            report issue:
                severity: high
                confidence: certain
                detail: `The financial switch accepted an inbound financial response MTI (0210) from an unauthenticated terminal socket, permitting fake authorization injection.`
                remediation: `Enforce strict MTI state machine validation in C; terminals must only send request MTIs (0100, 0200). Reject responses arriving on terminal-facing sockets and validate DE 64/128 MAC before processing.`
        end if
    end if
```

---

## 4. Threat Trees & Automated Test Assertion Profiles

### 4.1 Threat Trees (Attack Tree Notation)

#### Threat Tree 1: Compromise of NPCI UPI 2.0 Switch Payment State
```
Goal: Execute Unauthorized Account Debit or Fraudulent Merchant Settlement
├── 1.0 Bypass Common Library (CL) MPIN Verification
│   ├── 1.1 Hook Android Common Library SDK via Frida / ptrace (Violates RBI Mobile Hardening)
│   └── 1.2 Intercept and replay MPIN credential block <Creds>
├── 2.0 Forged Asynchronous Callback (RespPay)
│   ├── 2.1 Discover unauthenticated callback webhook URL (API8: Misconfiguration)
│   ├── 2.2 Inject spoofed XML with <result>SUCCESS</result> (API10: Unsafe Consumption)
│   └── 2.3 Exploit missing RSA-2048 digital signature verification on RespPay
└── 3.0 Tamper with Cryptographic Trust Token
    ├── 3.1 Extract static salt from decompiled PSP application
    ├── 3.2 Alter payee VPA and amount while retaining valid transaction ID (API2: Broken Auth)
    └── 3.3 Replay valid trust token across duplicate transaction requests (API2: Replay)
```

#### Threat Tree 2: Unauthorized Extraction of Citizen Demographics via UIDAI e-KYC 2.5
```
Goal: Harvest High-Resolution Demographic PII & Facial Photos
├── 1.0 Replay Captured Biometric PID Block
│   ├── 1.1 Sniff cleartext USB traffic from uncertified L0 biometric scanner
│   ├── 1.2 Replay encrypted PID block with modified AUA code (API1: BOLA)
│   └── 1.3 Exploit clock drift tolerance (> 5 minutes) on legacy ASA gateway (API2: Broken Auth)
├── 2.0 Exploit e-KYC Property Over-Exposure
│   ├── 2.1 Request simple auth (Yes/No) but force response parsing of <KycRes> (API3: Property Auth)
│   └── 2.2 Extract unmasked 12-digit Aadhaar and photo from unredacted logs (API3: Exposure)
└── 3.0 Decompression Bomb on Secure Offline QR Code
    ├── 3.1 Submit crafted 2D QR code payload with 1000x zlib expansion (API4: Resource Consumption)
    └── 3.2 Inject smuggled 0xFF bytes to truncate signature verification trailer
```

---

### 4.2 Automated Test Assertion Profiles (Gherkin / YAML Specification)

#### Profile 1: UPI 2.0 Transaction ID & Trust Token Verification Harness
```yaml
test_suite: "NPCI_UPI_2_0_SECURITY_AUDIT"
spec_version: "2.0"
governance: "RBI Master Direction RBI/2020-21/74 & NPCI UPI 2.0 Spec"

tests:
  - test_id: "UPI-SEC-001"
    name: "Enforce strict 35-character alphanumeric Txn ID validation"
    vector: "Inject non-alphanumeric or 36-character Txn ID into ReqPay"
    request:
      method: "POST"
      path: "/upi/ReqPay"
      headers:
        Content-Type: "application/xml"
      body: |
        <upi:ReqPay xmlns:upi="http://npci.org/upi/schema/">
          <Head ver="2.0" ts="2026-11-01T18:30:00+05:30" orgId="100001" msgId="MSG12345678901234567890123456789012"/>
          <Txn id="TXN!@#INVALID_35_CHAR_OVERFLOW_CHARS_123" note="Test" refId="REF123" refUrl="http://ref" ts="2026-11-01T18:30:00+05:30" type="PAY"/>
          <Payer addrType="VPA" handle="payer@upi"/>
          <Payee addrType="VPA" handle="payee@upi"/>
          <Amount value="100.00" curr="INR"/>
        </upi:ReqPay>
    assertions:
      - assert_status: 400
      - assert_body_contains: "U30" # Transaction not permitted / validation failure
      - assert_c_function: "upi_validate_txn_id() == -1"

  - test_id: "UPI-SEC-002"
    name: "Detect and reject replayed or forged trust token"
    vector: "Send ReqPay with valid XML but tampered trust token digest"
    request:
      method: "POST"
      path: "/upi/ReqPay"
      headers:
        X-UPI-Trust-Token: "DEADBEEF00000000000000000000000000000000000000000000000000000000"
    assertions:
      - assert_status: 401
      - assert_body_contains: "ZA" # Suspected fraud / security decline
      - assert_c_function: "upi_verify_trust_token() == -1"
```

#### Profile 2: ReBIT Account Aggregator Consent State & Key Exchange Harness
```yaml
test_suite: "REBIT_AA_CONSENT_AND_CRYPTO_AUDIT"
spec_version: "1.1.2"
governance: "Reserve Bank Information Technology Pvt. Ltd. (ReBIT) & DPDP Act 2023"

tests:
  - test_id: "AA-SEC-001"
    name: "Reject X25519 identity / low-order point key exchange"
    vector: "Submit all-zero public key in /FI/request key material"
    request:
      method: "POST"
      path: "/FI/request"
      headers:
        Content-Type: "application/json"
      body: |
        {
          "consentId": "550e8400-e29b-41d4-a716-446655440000",
          "KeyMaterial": {
            "cryptoAlg": "ECDH",
            "curve": "Curve25519",
            "params": "",
            "DHPublicKey": {
              "KeyValue": "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA="
            },
            "Nonce": "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA="
          }
        }
    assertions:
      - assert_status: 400
      - assert_body_contains: "INVALID_KEY_MATERIAL"
      - assert_c_function: "rebit_compute_shared_secret() == -1"

  - test_id: "AA-SEC-002"
    name: "Prevent unauthorized state transition from REVOKED to ACTIVE"
    vector: "Attempt to trigger FI fetch on a revoked consent artifact"
    assertions:
      - assert_status: 403
      - assert_body_contains: "CONSENT_REVOKED"
      - assert_c_function: "rebit_consent_transition(REBIT_CONSENT_STATE_REVOKED, REBIT_EVENT_CUSTOMER_RESUME) == REBIT_CONSENT_STATE_REVOKED"
```

---

## 5. Comprehensive Defensive Controls & Statutory Compliance Matrix

The following matrix connects each OWASP API category with authoritative Indian statutory regulations, pure C system primitives, and hardened architectural controls.

| OWASP API Category | Primary Statutory Mandate | Technical Compliance Requirement | Hardened Pure C Implementation Pattern | Invalidation / Rejection Condition |
|---|---|---|---|---|
| **API1: BOLA** | **DPDP Act 2023 Sec 6 & 8** (Data Fiduciary obligations); **RBI Master Direction 1.1** | Enforce tenant and subject authorization checks at the data layer before accessing records. | Multi-tenant boundary validation comparing authenticated user UID against `ByteSlice` record keys without heap allocation. | Query object ID does not match session user ID $\to$ HTTP 403 / UPI `U30`. |
| **API2: Broken Auth** | **RBI Master Direction 1.2** (Dynamic AFA); **CERT-In Mandate 1** (NPL NTP) | Cryptographic binding of transaction amount and payee to dynamic challenge; strict $\pm 5\text{-ms}$ clock synchronization. | `upi_sign_trust_token()` with RSA-2048; `uidai_decrypt_pid_block()` checking AAD timestamp within $\pm 300\text{ s}$ window. | Timestamp drift $> 300\text{ s}$ or signature mismatch $\to$ Reject, log alert. |
| **API3: Property Auth** | **RBI CoFT Directive** (Storage prohibition); **DPDP Act 2023 Sec 11** | Zero storage of raw PAN/CVV; strict masking of Aadhaar and bank account numbers in API responses. | Bounded `ByteSlice` output formatters writing masked identifiers (`XXXX-XXXX-1234`, `****-****-****-5678`) directly to static output buffers. | Presence of unmasked 16-digit PAN in logs or responses $\to$ Critical violation. |
| **API4: Resource Consumption** | **CERT-In Mandate 3**; **Host Hardware Ceiling** (8 GB RAM, no battery) | Prevent OOM killer invocation; bound all socket read buffers and XML/JSON parser depths. | Arena allocators with fixed static ceilings; zero dynamic memory allocations (`malloc`/`free`) in packet parsing paths. | Input frame exceeds maximum bounded struct length $\to$ Immediate drop. |
| **API5: BFLA** | **RBI Master Direction 1.1** (Application Security Life Cycle); **SEBI CS Framework** | Strict server-side RBAC on all administrative, clearing, and reversal endpoints. | Deterministic bitmask permission checks (`session_roles & REQUIRED_ROLE_MASK`) executed before routing function pointers. | Insufficient role bitmask $\to$ HTTP 403 / ISO 8583 Response Code `05` (Do Not Honor). |
| **API6: Business Flows** | **RBI Master Direction 1.3** (Real-Time Fraud Monitoring) | Rate limiting, velocity checks per VPA/card within rolling 1-min and 24-hr windows. | Lock-free circular ring buffers tracking transaction timestamps per VPA; return UPI `U16` (Risk Threshold Exceeded) on velocity spikes. | Velocity $> 10\text{ txns/min}$ or impossible travel speed $\to$ Force step-up AFA. |
| **API7: SSRF** | **CERT-In Direction 2(b)** (Unauthorized access); **RBI Cyber Security** | Strict IP and domain allowlisting for callback and webhook dispatch destinations. | Destination socket parsing resolving hostnames to IP addresses; drop all packets resolving to `127.0.0.0/8`, `10.0.0.0/8`, `169.254.0.0/16`. | Outbound IP matches private/loopback CIDR range $\to$ Abort socket connection. |
| **API8: Misconfiguration** | **CERT-In Mandate 1 & 3**; **PCI-DSS v4.0 Req 2 & 4** | Enforce TLS 1.3 exclusively; disable legacy CBC ciphers; strip verbose debug stack traces in production. | Compile-time hardening (`-D_FORTIFY_SOURCE=3`, `-fstack-protector-strong`); RFC 5424 structured syslog output omitting internal stack traces. | Incoming TLS handshake $< \text{TLS 1.3}$ $\to$ Reject connection at socket layer. |
| **API9: Inventory Mgmt** | **RBI Master Direction 1.1** (ASLC); **CERT-In Mandate 5** | Immediate deprecation and decommissioning of legacy API versions lacking modern security controls. | Automated API router strictly rejecting obsolete namespace headers (`http://npci.org/upi/schema/1.0`, UIDAI Auth 1.6). | Deprecated schema version tag detected $\to$ HTTP 410 Gone / UPI `U28`. |
| **API10: Unsafe Consumption** | **SEI CERT C Rule ENV32-C**; **MISRA C:2012 Rule 21.3** | Validate, sanitize, and verify signatures on all data ingested from upstream switches and clearing networks. | Zero-copy bounded slice parsers with defensive bounds checking before invoking business state transitions. | Upstream digital signature verification fails $\to$ Mark transaction `ERROR`. |

---

## 6. Systems C Hardening & Secure Coding Rules Reference

All security engines, API parsers, and financial switches deployed within this architecture must adhere strictly to the following pure C99/C11 standards:

1. **SEI CERT C Coding Standard**:
   - **INT30-C / INT32-C**: Prevent unsigned and signed integer wrapping in financial amount calculations (amounts stored in integer paise, e.g. `uint64_t max_amount_paisa`).
   - **STR31-C**: Guarantee null-termination on all string copy operations (`sys_safe_strncpy()`).
   - **MEM34-C**: Zero heap usage in hot packet loops; utilize static arena memory pools.
   - **MSC30-C**: Leverage cryptographically secure random number generation (`/dev/urandom` or hardware RNG) for transaction nonces and salt generation.

2. **MISRA C:2012 / C:2023 Guidelines**:
   - **Rule 21.3**: Dynamic memory allocation (`malloc`, `calloc`, `realloc`, `free`) shall not be used.
   - **Rule 11.4**: Conversions between a pointer to object and an integral type shall not be performed (except memory-mapped I/O hardware primitives).
   - **Rule 14.3**: Controlling expressions shall not be invariant, ensuring loops have verifiable termination conditions.

3. **Compiler Hardening & Toolchain Flags**:
   - Compilation under `gcc` or `clang` requires:
     ```bash
     -Wall -Wextra -Werror -O2 \
     -D_FORTIFY_SOURCE=3 \
     -fstack-protector-strong \
     -ftrivial-auto-var-init=zero \
     -fstack-clash-protection \
     -fPIE -pie -Wl,-z,relro,-z,now
     ```

4. **Crash-Resilient Persistence Architecture**:
   - Operating on mains power without battery backup requires atomic write-rename patterns:
     $$\text{Write Temp File} \longrightarrow \text{fsync()} \longrightarrow \text{Atomic rename()}$$
   - Write-Ahead Logging (WAL) ensures instant recovery without database corruption upon unexpected power termination.

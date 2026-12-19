# Reserve Bank of India (RBI) Cybersecurity & Payment Directives

## Regulatory Authority & Sovereign Mandate
- **Statutory Authority**: Section 10(2) read with Section 18 of the Payment and Settlement Systems Act, 2007 (Act 51 of 2007) and Section 35A of the Banking Regulation Act, 1949.
- **Issuing Authority**: Reserve Bank of India (RBI), Department of Payment and Settlement Systems (DPSS) & Department of Supervision (DoS).
- **Core Directives Covered**:
  1. Master Direction on Digital Payment Security Controls (RBI/2020-21/74 dated February 18, 2021).
  2. Directive on Storage of Payment System Data (Data Localization - RBI/2017-18/153 dated April 6, 2018).
  3. Tokenisation – Card Transactions (Card-on-File Tokenisation [CoFT] - Circulars DPSS.CO.PD No.1463/02.14.003/2018-19 and CO.DPSS.POLC.No.S-516/02-14-003/2021-22).
- **Sovereign Primacy**: These directives establish non-negotiable financial security constraints that override commercial expediency. Non-compliance results in statutory operational bans, civil penalties, and cancellation of authorization to operate payment systems in India.

---

## 1. Master Direction on Digital Payment Security Controls

### 1.1 Governance & Application Security Life Cycle (ASLC)
- **Primary Citation**: RBI/2020-21/74 DoS.CO.CSITE.SEC.No.1852/31.01.015/2020-21.
- **Mandatory ASLC Standards**:
  - Regulated entities (Banks, Authorized Payment System Operators, System Participants) must formulate and enforce a formal secure software development lifecycle policy.
  - **Threat Modeling**: Documented threat modeling must be executed during the architecture phase prior to code implementation.
  - **Secure Coding Standard**: Code must strictly conform to documented standards (e.g., SEI CERT C, MISRA C:2012/2023, OWASP Secure Coding Practices) with zero dynamic memory allocation in packet handling loops.
  - **Automated Security Testing**: Integration of Static Application Security Testing (SAST) and Software Composition Analysis (SCA) directly into CI/CD build pipelines. Build must fail on high/critical findings.
  - **Independent VAPT**: Mandatory Vulnerability Assessment and Penetration Testing (VAPT) performed by an independent, CERT-In empanelled cybersecurity auditing firm prior to any major production release or at least annually.
  - **Source Code Review**: Critical switching software (UPI, IMPS, RTGS, NEFT, ATM switch) must undergo formal peer and automated source code security audits.

### 1.2 Dynamic Additional Factor of Authentication (AFA)
- **Dynamic Transaction Binding**: AFA (e.g., OTP, challenge-response token, biometric artifact) must be dynamically linked to:
  1. The exact transaction amount.
  2. The specific beneficiary / payee identifier.
- **Challenge Lifecycle**:
  - OTPs or challenge tokens must have a strict expiration ceiling (maximum 3 minutes).
  - Maximum 3 consecutive incorrect attempts allowed before locking the authentication session.
  - Dynamic challenge generation must leverage cryptographically secure pseudo-random number generators (CSPRNG) seeded from hardware entropy (`/dev/urandom` or hardware RNG).
- **Exemptions**: Strict limits apply (e.g., contactless card tap-and-go up to ₹5,000 without PIN, e-mandates up to ₹15,000/₹100,000 for mutual funds/credit card payments with pre-registration AFA).

### 1.3 Continuous Real-Time Fraud Monitoring Engine
Systems must deploy continuous, automated fraud monitoring engines operating before transaction authorization:
- **Velocity Checks**: Frequency of transactions per card, account, IP address, and device ID within rolling 1-minute, 1-hour, and 24-hour windows.
- **Geographic Anomaly Detection**: Unreasonable physical distance between consecutive transaction origins within time deltas (impossible travel speed).
- **Device Fingerprinting**: Hardware UUID, MAC, OS kernel build, browser fingerprint, and SIM card IMSI binding for mobile banking apps.
- **IP Reputation & Geofencing**: Real-time evaluation against commercial and threat intelligence IP blacklists, TOR exit nodes, and anonymous VPN/proxy networks.
- **Adaptive Action Matrix**:
  - Low Risk: Immediate authorization.
  - Medium Risk: Step-up authentication (force dynamic challenge / out-of-band biometric verification).
  - High Risk: Immediate automated transaction block and real-time security alert dispatch.

### 1.4 Session Controls & Mobile App Hardening
- **Inactivity Timeout**: Server-side session termination after a maximum of **5 minutes** of client inactivity on mobile and web banking channels.
- **Session Termination**: Complete destruction of server-side session tokens, database pointers, and transient cryptographic context immediately upon user logout.
- **One-Device-One-Account Enforcement**: Mobile banking applications must strictly bind the registered account to a single mobile device hardware signature and validated SIM identity.
- **Anti-Tampering Controls**: Mobile apps must detect root/jailbreak status, emulator execution, debugger attachment (`ptrace`), and memory hooking frameworks (Frida, Xposed), terminating immediately upon detection.

---

## 2. Card-on-File Tokenisation (CoFT)

### 2.1 The Absolute Storage Prohibition
Under RBI Circulars DPSS.CO.PD No.1463/02.14.003/2018-19 and CO.DPSS.POLC.No.S-516/02-14-003/2021-22:
- **Strict Prohibition**: No entity in the payment chain—other than the card issuing bank and the authorized Card Network (RuPay, Visa, Mastercard)—shall store the Actual Card Data (ACD), including:
  - 16-digit Primary Account Number (PAN).
  - Card Verification Value (CVV / CVC).
  - Card Expiry Date (Month / Year).
  - Card PIN.
- Any historical raw card data previously stored by merchants, Payment Aggregators (PAs), or Payment Gateways (PGs) was mandated to be completely purged.

### 2.2 Authorized Token Service Provider (TSP) Architecture
Only authorized Card Networks or Card Issuing Banks act as Token Service Providers (TSPs):
```
+-------------------------------------------------------------------------------------------------+
|                                 RBI CoFT TOKENIZATION FLOW                                      |
+-------------------------------------------------------------------------------------------------+
| Customer Browser/App  ──[Raw PAN/CVV over TLS 1.3]──>  Authorized TSP (Card Network/Issuer)    |
|                                                                    │                            |
|                                                     [Generates Device/Merchant Token]           |
|                                                                    ▼                            |
| Merchant Server       <──[Stores strictly Token, TRN, Truncated PAN (Last 4 digits)]────────────|
+-------------------------------------------------------------------------------------------------+
```

### 2.3 Permissible Storage Fields for Merchants and Aggregators
Merchants and non-bank payment intermediaries may store **only**:
1. **Token**: A surrogate cryptographic string unique to the merchant, card, and device token requestor.
2. **Token Reference Number (TRN)**: Unique transaction reference returned by the TSP.
3. **Truncated PAN**: Last 4 digits of the actual card number (for user identification/display purposes only).
4. **Card Issuer & Network Name**: (e.g., "State Bank of India - RuPay").

---

## 3. Storage of Payment System Data (100% Data Localization)

### 3.1 Statutory Directive
- **Primary Citation**: RBI Directive RBI/2017-18/153 DPSS.CO.OD No. 2785/06.08.005/2017-2018 dated April 6, 2018.
- **Core Sovereign Rule**: All system providers shall ensure that the **entire data relating to payment systems operated by them is stored in a system only in India**.

### 3.2 Scope of Covered Payment Data
The data localization mandate covers the complete end-to-end payment data lifecycle:
1. **Transaction Data**: Customer name, mobile number, email, Aadhaar number (where permitted), PAN, account number, IFSC, UPI VPA.
2. **Payment Credentials**: PIN, OTP, password, card security codes, token-to-PAN mappings, biometric templates.
3. **Authorization & Settlement Data**: Request and response messages, MTIs (ISO 8583), clearing files, settlement advice, fee breakdowns.
4. **System & Audit Telemetry**: Database transaction journals, network logs, firewall logs, server audit trails, and administrative access records.

### 3.3 Cross-Border Processing & The 24-Hour Purge Rule
- For transactions with a foreign component (e.g., an Indian cardholder transacting abroad, or international card used in India):
  - Processing may occur outside India if necessary for international routing.
  - **The 24-Hour Purge Mandate**: Immediately upon completion of the overseas processing, the data must be transmitted back to systems located exclusively in India, and **all payment data must be permanently and irreversibly purged from overseas servers and cloud instances within 24 hours**.
  - No copy of payment data may remain on any system, backup tape, cache, or log file outside Indian territory after 24 hours.

### 3.4 Annual System Audit Report (SAR)
- All payment system operators must submit an annual System Audit Report (SAR) conducted by a **CERT-In empanelled cybersecurity auditor**.
- The SAR must include a specific, unqualified compliance certificate confirming that 100% of payment system data resides exclusively within India and that no overseas leakage exists.

---

## 4. Systems C Architecture & Hardening Constraints

```
+-------------------------------------------------------------------------------------------------+
|                         RBI DIRECTIVES SYSTEMS C IMPLEMENTATION LAYER                           |
+-------------------------------------------------------------------------------------------------+
| 1. In-Memory PAN Scrub Filter | Zero raw PAN in logs; regex-based dynamic byte overwriting      |
| 2. Ephemeral Arena Buffer     | Memory allocated in fixed arena; explicit_bzero on transaction exit|
| 3. Domestic Storage Gate      | Network sockets bind only to Indian domestic IP addresses       |
| 4. Hardware Entropy Seeding   | CSPRNG seeded via getrandom(2) / RDRAND for dynamic AFA tokens   |
| 5. Crash-Safe WAL Journal     | Atomic write-rename with fsync for 100% crash resilience        |
+-------------------------------------------------------------------------------------------------+
```

### Pure C Defense Rules:
1. **Memory Sanitization (`explicit_bzero`)**: Functions handling cardholder or authentication data must call `explicit_bzero(buf, len)` before returning, preventing compiler dead-store elimination (SEI CERT C rule MSC06-C).
2. **PAN Scrub Filter**: Log formatters must inspect every string slice using regex `\b(?:\d{4}[ -]?){3}\d{4}\b`. Any matching sequence is scrubbed to `************1234` before reaching `syslog` or disk.
3. **Domestic Socket Enforcement**: Network daemons must enforce IP routing policies; any attempted outbound socket connection to an IP outside Indian subnets for payment data replication fails with `EACCES` and triggers an immediate CERT-In incident category 3 alert.

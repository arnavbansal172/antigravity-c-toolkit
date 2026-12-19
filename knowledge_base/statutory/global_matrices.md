# Global Compliance Matrices & The India-First Harmonization Framework

## Architectural Overview & The "India-First" Sovereign Mandate
The systems developed in this workspace follow an explicit **"India-First" compliance hierarchy**:
> *"First we will make everything India compliant, then world compliant."*

Sovereign Indian statutes (DPDP Act 2023, CERT-In Directions 2022, RBI Payment Directives) establish mandatory non-negotiable legal baselines backed by statutory penalties up to ₹250 Crore, criminal sanctions, and operational shutdowns. Global frameworks (NIST, MITRE, GDPR, PCI-DSS, HIPAA) serve as rigorous engineering defense and international interoperability overlays.

```
+-------------------------------------------------------------------------------------------------+
|                                 THE 3-LEVEL COMPLIANCE HIERARCHY                                |
+-------------------------------------------------------------------------------------------------+
| LEVEL 1: SOVEREIGN INDIAN STATUTORY BASE (Non-Negotiable Legal Mandate)                         |
| - DPDP Act 2023: Sec 4-10, 11-14, 16, 33 (Penalties up to ₹250 Cr)                              |
| - CERT-In Directions 2022: 6-hour incident report, 180-day domestic log retention, NTP clock sync|
| - RBI Payment Directives: 100% domestic data localization, CoFT raw PAN ban, dynamic AFA, ASLC  |
| - UIDAI Aadhaar Act 2016: PID block encryption (RSA-2048 + AES-GCM), Verhoeff check-digit      |
+-------------------------------------------------------------------------------------------------+
                                                │
                                                ▼
+-------------------------------------------------------------------------------------------------+
| LEVEL 2: INDIAN COMMERCIAL, TAXATION & SECTORAL SCHEMES                                         |
| - MSME Udyam (19-char format, automated CBDT/GSTN composite classification)                     |
| - NIC e-Invoice: 64-char SHA-256 IRN hash calculation, Signed QR code JWT check, JSON v1.1      |
| - GSTN GSTR-1/3B/9 & e-Way Bill APIs (threshold > ₹50,000, 200 km/day validity protocol)       |
| - FSSAI FoSCoS (14-digit license anatomy), DGFT IEC & ICEGATE Customs EDI, MeitY SPECS/BIS CRS |
+-------------------------------------------------------------------------------------------------+
                                                │
                                                ▼
+-------------------------------------------------------------------------------------------------+
| LEVEL 3: GLOBAL ENGINEERING & DEFENSIVE HARMONIZATION                                           |
| - NIST: SP 800-53 Rev. 5, SP 800-218 (SSDF v1.1), SP 800-160 Systems Security Engineering      |
| - MITRE: ATT&CK Enterprise Matrix, CWE Top 25 Most Dangerous Software Weaknesses, CAPEC        |
| - PCI-DSS v4.0: 12 Principal Requirements, CDE segmentation, zero SAD retention                 |
| - GDPR: Regulation (EU) 2016/679 Articles 25 (By Design/Default) & 32 (TOMs)                    |
| - Health Standards: HIPAA § 164.312 Technical Safeguards, DISHA, ABDM Federated Architecture   |
+-------------------------------------------------------------------------------------------------+
```

---

## 1. NIST Security & Software Development Frameworks

### 1.1 NIST SP 800-53 Rev. 5 (Security and Privacy Controls)
Key control families implemented across the systems architecture:
- **Access Control (AC)**:
  - *AC-2 / AC-3*: Least privilege and role-based access control (RBAC). In C modules, internal state structures are encapsulated behind opaque pointers.
  - *AC-17*: Remote access strictly authenticated via multi-factor authentication (MFA) and encrypted tunnels.
- **Audit and Accountability (AU)**:
  - *AU-2 / AU-6*: Comprehensive event logging aligned with CERT-In 180-day rolling retention.
  - *AU-8*: Time stamp accuracy enforced via stratum-1 NTP synchronization with NPL/NIC.
  - *AU-9*: Protection of audit information via Write-Ahead Logging (WAL) and append-only cryptographic hashes.
- **System and Communications Protection (SC)**:
  - *SC-8 / SC-13*: Cryptographic protection in transit (TLS 1.3) and at rest (AES-256-GCM) with constant-time implementations.
  - *SC-28*: Protection of data at rest with zero plain-text storage of credentials.
- **Supply Chain Risk Management (SR)**:
  - *SR-3*: Complete provenance tracking; zero unverified third-party libraries; pure C standard library and verified freestanding headers only.

### 1.2 NIST SP 800-218 (Secure Software Development Framework - SSDF v1.1)
SSDF organizes software defense into four core task groups:
1. **Prepare the Organization (PO)**:
   - Define and document security requirements; enforce secure coding policies (SEI CERT C, MISRA C:2012/2023).
   - Configure compiler toolchain hardening (`-Wall -Wextra -Werror -O2 -D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fPIE -pie -Wl,-z,relro,-z,now`).
2. **Protect the Software (PS)**:
   - Protect source code from unauthorized access and tampering via Git signed commits.
   - Maintain a software bill of materials (SBOM) and verify cryptographic integrity of all build inputs.
3. **Produce Well-Secured Software (PW)**:
   - Design software using secure architectures (zero-heap arenas, bounded `ByteSlice` primitives).
   - Execute continuous Static Application Security Testing (SAST) using GCC `-fanalyzer`, Clang-Tidy, and `cppcheck`.
4. **Respond to Vulnerabilities (RV)**:
   - Rapid vulnerability triage; continuous tracking against MITRE CWE Top 25; automated patch workflow.

### 1.3 NIST SP 800-160 Vol 1 & 2 (Systems Security & Cyber Resiliency)
- **Four Resiliency Goals**:
  1. *Anticipate*: Threat modeling against adverse events, power cutoffs, and wire tampering.
  2. *Withstand*: Graceful degradation under load; lock-free circular ring buffers absorbing traffic spikes.
  3. *Recover*: Crash-resilient atomic write-rename and WAL log replay immediately restoring consistent state on reboot.
  4. *Adapt*: Dynamic parameter reconfiguration without restarting core service daemons.

---

## 2. MITRE Matrices & Memory Safety Hardening

### 2.1 MITRE ATT&CK Enterprise Matrix
Mapping defensive engineering controls to adversary tactics:
- **Initial Access (TA0001)**:
  - *T1190 (Exploit Public-Facing Application)*: Mitigated by bounds-checked wire parsers and zero dynamic heap allocation.
- **Execution (TA0002)**:
  - *T1059 (Command and Scripting Interpreter)*: Mitigated by absolute prohibition of `system(3)`, `popen(3)`, or shell invocation in C code.
- **Defense Evasion (TA0005)**:
  - *T1070 (Indicator Removal on Host)*: Prevented by append-only WORM audit logs and cryptographic HMAC checkpoints.
- **Credential Access (TA0006)**:
  - *T1110 (Brute Force)*: Dynamic AFA rate limiting and 3-attempt session lockout.
- **Exfiltration (TA0010)**:
  - *T1048 (Exfiltration Over Alternative Protocol)*: Mitigated by kernel-level socket binding and strict domestic egress filtering.

### 2.2 MITRE CWE Top 25 Most Dangerous Software Weaknesses & Systems C Mitigations

| Rank | CWE ID | Vulnerability Name | Systems C Architectural Mitigation |
|---|---|---|---|
| 1 | **CWE-787** | Out-of-bounds Write | Length-prefixed bounded `ByteSlice` with explicit length checks; zero unbounded pointers; compiler `-fstack-protector-strong`. |
| 2 | **CWE-79** | Cross-Site Scripting (XSS) | Strict context-aware output encoding on any HTTP response generation. |
| 3 | **CWE-89** | SQL Injection | Zero string concatenation in query construction; prepared statements with parameterized binds only. |
| 4 | **CWE-416** | Use After Free (UAF) | Zero runtime `malloc`/`free`; bump-pointer Arena allocators with monotonic lifetime and unified reset. |
| 5 | **CWE-78** | OS Command Injection | Complete elimination of shell spawning; POSIX `execve` with fixed static argument arrays only. |
| 6 | **CWE-20** | Improper Input Validation | Strict format/regex parsers checking all packet fields prior to protocol state machine processing. |
| 7 | **CWE-125** | Out-of-bounds Read | Bounded slice read primitives checking `offset + len <= capacity` before returning pointer. |
| 8 | **CWE-22** | Path Traversal | Canonicalization of file paths via `realpath(3)` and verification that path resides inside base sandbox directory. |
| 9 | **CWE-352** | Cross-Site Request Forgery (CSRF) | SameSite cookie attributes and cryptographically bound anti-CSRF challenge tokens. |
| 10 | **CWE-434** | Unrestricted File Upload | Strict file signature (magic byte) verification and fixed upload size ceilings. |
| 11 | **CWE-862** | Missing Authorization | Mandatory capability and token check on every entry point. |
| 12 | **CWE-476** | NULL Pointer Dereference | Pre-condition assertion and explicit `if (ptr == NULL) return ERR;` on all API entry points. |
| 13 | **CWE-287** | Improper Authentication | Dynamic multi-factor authentication (AFA) and session token cryptographic verification. |
| 14 | **CWE-190** | Integer Overflow | Arithmetic checked via compiler builtins (`__builtin_add_overflow`, `__builtin_mul_overflow`). |
| 15 | **CWE-502** | Deserialization of Untrusted Data | Binary wire parsing strictly mapped to packed C structs without polymorphic deserializers. |

---

## 3. GDPR (Regulation EU 2016/679) Technical Harmonization

### 3.1 Article 25: Data Protection by Design and by Default
- **Data Minimization**: Systems collect and process only the minimal data fields required for the specific API transaction.
- **Pseudonymization**: Identifiers (PAN, Aadhaar) are pseudonymized into surrogate tokens (CoFT, Virtual ID) at the network perimeter.
- **Bounded Retention**: Ephemeral processing in memory arenas; zero residual plain-text data once transaction response is dispatched.

### 3.2 Article 32: Security of Processing (Technical and Organizational Measures - TOMs)
- **Encryption**: AES-256-GCM for storage at rest; TLS 1.3 for data in transit with forward secrecy.
- **Confidentiality, Integrity & Availability**: Enforced through hardware-isolated keys, SHA-256 integrity digests, and redundant crash-safe logging.
- **Restoration of Availability**: Power-safe atomic persistence guarantees that systems resume in a consistent state within seconds of reboot.
- **Testing & Evaluation**: Automated SAST, DAST, and fuzzing integrated into build verification pipelines.

---

## 4. PCI-DSS v4.0 Payment Security Standard

### 4.1 Cardholder Data Environment (CDE) Scoping
- Strict network segmentation isolating CDE systems from corporate, development, and external networks.
- All systems within CDE scope must enforce the 12 Principal Requirements:

| Req # | PCI-DSS v4.0 Principal Requirement | Implementation Control |
|---|---|---|
| **Req 1** | Install and Maintain Network Security Controls | Host-based iptables/nftables restricting traffic strictly to authorized banking switch ports. |
| **Req 2** | Apply Secure Configurations | Hardened Linux OS kernel; removal of all default credentials, unused services, and compilers on prod nodes. |
| **Req 3** | Protect Stored Account Data | Zero Sensitive Authentication Data (SAD) storage (CVV, PIN banned). CoFT tokenization with raw PAN ban. |
| **Req 4** | Protect Cardholder Data with Strong Cryptography in Transit | Mandatory TLS 1.2 / TLS 1.3 with AES-GCM or ChaCha20-Poly1305 ciphers over open public networks. |
| **Req 5** | Protect All Systems Against Malware | Read-only root filesystem partitions and binary integrity monitoring (`dm-verity`). |
| **Req 6** | Develop and Maintain Secure Systems and Software | Enforce ASLC, SAST/DAST, and SEI CERT C coding standards. |
| **Req 7** | Restrict Access to System Components by Business Need-to-Know | Role-based capability models with zero shared accounts. |
| **Req 8** | Identify Users and Authenticate Access | Multi-factor authentication (MFA) required for all administrative access. |
| **Req 9** | Restrict Physical Access to Cardholder Data | Physical server chassis intrusion detection and locked rack enclosures. |
| **Req 10** | Log and Monitor All Access to System Components | Automated audit logging aligned with CERT-In 180-day retention and continuous daily review. |
| **Req 11** | Test Security of Systems and Networks Regularly | Quarterly external ASV vulnerability scans and annual independent penetration tests. |
| **Req 12** | Support Information Security with Organizational Policies | Comprehensive security governance, incident response plans, and annual training. |

---

## 5. Healthcare Data Standards (HIPAA, DISHA & ABDM)

### 5.1 HIPAA Security Rule (§ 164.312 Technical Safeguards)
- **Access Control (§ 164.312(a))**: Unique user identification, emergency access procedure ("break-glass"), and automated session termination.
- **Audit Controls (§ 164.312(b))**: Recording and examination of activity in systems containing or using Electronic Protected Health Information (ePHI).
- **Integrity (§ 164.312(c))**: Cryptographic mechanisms (SHA-256 HMAC) to corroborate that ePHI has not been altered or destroyed in an unauthorized manner.
- **Transmission Security (§ 164.312(e))**: Guard against unauthorized access to ePHI in transit over electronic communications networks via end-to-end encryption.

### 5.2 DISHA (Digital Information Security in Healthcare Act - India)
- **Custodianship Model**: Clinical establishments act strictly as custodians of digital health data (DHD). Ownership of DHD remains exclusively with the individual patient.
- **Statutory Purpose Limitation**: DHD may be used only for delivering healthcare services, medical education, or approved public health research with explicit consent.
- **Absolute Commercial Prohibition**: Explicit statutory prohibition against selling, leasing, or commercially monetizing patient digital health records to insurance providers, pharmaceutical corporations, or data aggregators.

### 5.3 Ayushman Bharat Digital Mission (ABDM - National Health Authority)
- **Federated Architecture**: Decentralized health data exchange where data remains stored at source (Health Information Provider - HIP) and is transferred to Health Information User (HIU) only upon verifiable consent via Health Information Exchange - Consent Manager (HIE-CM).
- **Core Identifiers**:
  - *ABHA Number*: 14-digit unique identifier formatted as `XX-XXXX-XXXX-XXXX`.
  - *ABHA Address*: Unique user-selected handle formatted as `username@abdm`.
- **Payload Encryption & Key Agreement**:
  - Encrypted transfers utilize **Diffie-Hellman Key Exchange over Curve25519** (`X25519`).
  - Sender and receiver negotiate a shared secret to derive ephemeral AES-256-GCM symmetric session keys.
  - Payloads are serialized in **HL7 FHIR Release 4 (Fast Healthcare Interoperability Resources)** JSON format, containing clinical resources (Condition, Observation, DiagnosticReport, MedicationRequest).

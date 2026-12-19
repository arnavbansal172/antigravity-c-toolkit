# Master Regulatory, Wire Protocols & Standards Reference Catalog

## Institutional Overview & Authority
This directory compiles authoritative citations, primary gazette notifications, statutory circular numbers, binary wire formats, cryptographic schemas, RFC standards, and Model Context Protocol (MCP) server specifications utilized across the enterprise DPI, payments, and hardened systems architecture.

---

## 1. Sovereign Indian Statutory Acts & Gazette Notifications

| Statute / Regulation | Enacting Authority | Primary Gazette / Circular Reference | Core Legal Mandates |
|---|---|---|---|
| **Digital Personal Data Protection Act, 2023** | Parliament of India / MeitY | Act No. 22 of 2023; Gazette of India Extraordinary Part II—Sec 1, No. 28, August 11, 2023. | Sections 1-44; Notice & Consent; Data Principal rights; DPBI breach reporting; Penalties up to ₹250 Cr under Section 33. |
| **CERT-In Directions under Section 70B(6)** | CERT-In / MeitY | Order No. 20(3)/2022-CERT-In dated April 28, 2022. | 6-hour incident reporting window (20 incident types); 180-day domestic ICT log retention; NPL/NIC stratum-1 clock synchronization. |
| **RBI Master Direction on Digital Payment Security Controls** | Reserve Bank of India (DoS) | RBI/2020-21/74 DoS.CO.CSITE.SEC.No.1852/31.01.015/2020-21 dated February 18, 2021. | ASLC secure coding and independent VAPT; Dynamic AFA bound to amount and payee; Real-time fraud monitoring; 5-minute session timeout. |
| **RBI Payment Data Localization Directive** | Reserve Bank of India (DPSS) | RBI/2017-18/153 DPSS.CO.OD No. 2785/06.08.005/2017-2018 dated April 6, 2018. | 100% domestic payment data storage in India; 24-hour return-and-purge rule for cross-border processing; Annual SAR audit. |
| **RBI Card-on-File Tokenisation (CoFT)** | Reserve Bank of India (DPSS) | Circulars DPSS.CO.PD No.1463/02.14.003/2018-19 and CO.DPSS.POLC.No.S-516/02-14-003/2021-22. | Prohibition on storing raw PAN, CVV, expiry date, PIN; TSP network token architecture; Merchants store Token, TRN, truncated PAN. |
| **Aadhaar Act 2016 (Targeted Delivery)** | Parliament of India / UIDAI | Act No. 18 of 2016; Aadhaar (Authentication and Offline Verification) Regulations. | PID block encryption (RSA-2048 + AES-256-GCM); Verhoeff check-digit; Secure offline XML/QR verification. |
| **MSME Composite Classification** | Ministry of MSME | Gazette Notification S.O. 2119(E) dated June 26, 2020. | 19-char Udyam identifier format; Micro/Small/Medium composite criteria (Investment and Turnover thresholds). |
| **CGST e-Invoice Rule 48(4)** | CBIC / Department of Revenue | Central Goods and Services Tax Rules, 2017, Rule 48(4) & Notification No. 13/2020-Central Tax. | Mandatory B2B invoice registration on IRP; 64-char SHA-256 IRN hash; Signed QR code verification. |
| **CGST e-Way Bill Rule 138** | CBIC / Department of Revenue | Central Goods and Services Tax Rules, 2017, Rule 138 & Notification No. 12/2018-Central Tax. | Consignment threshold > ₹50,000; Part A/Part B format; 200 km/day (normal) and 20 km/day (ODC) validity rules. |
| **FSSAI Food Licensing Regulations** | FSSAI / MoHFW | FSS (Licensing and Registration of Food Businesses) Regulations, 2011; FoSCoS portal. | 14-digit license/registration anatomy; Basic, State, Central thresholds; FSDB color coding; Schedule 4 hygiene audits. |
| **Foreign Trade Policy (FTP 2023)** | DGFT / Ministry of Commerce | Notification No. 01/2023-DGFT dated March 31, 2023. | 10-digit PAN-based Importer-Exporter Code (IEC); ICEGATE Customs EDI flat-file protocols; 8-digit ITC-HS codes. |
| **MeitY Electronics Orders (SPECS & CRS)** | MeitY | Notifications W-38/15/2020-IPHW (SPECS) and Electronics Order 2012 (BIS CRS). | 25% capex incentive for components; Mandatory BIS CRS safety testing under IS 13252, IS 16046, IS 616. |

---

## 2. Wire Protocol Specifications & Schemas

### 2.1 NPCI Unified Payments Interface (UPI 2.0)
- **Primary XML Namespace**: `http://npci.org/upi/schema/`
- **Core Request & Response Payloads**:
  - `ReqPay`: Payer VPA, Payee VPA, Amount (`curr="INR"`), `<Head ver="2.0">`, `<Meta>`, exactly 35-character alphanumeric `<Txn id>`, encrypted `<Creds>` block.
  - `RespPay`: Transaction status (`SUCCESS`, `FAILURE`, `PENDING`), NPCI Reference ID (`rrn`), response code.
- **Cryptographic Trust Token**:
  - Concatenation sequence: `credType|txnId|appId|mobileNo|deviceId|payer|payee|amount`
  - Signed via PKI (RSA-2048 / SHA-256) with Hardware Security Module (HSM) key isolation.

### 2.2 UIDAI Aadhaar Auth 2.5 & e-KYC 2.5
- **PID Block Encryption**:
  - Ephemeral Session Key: 256-bit AES key generated per transaction.
  - Encryption Mode: AES-256-GCM authenticated encryption.
  - Ephemeral Key Wrapping: Session key encrypted using UIDAI Public Certificate (RSA-2048 / PKCS#1 OAEP with SHA-256).
  - Integrity Signature: HMAC-SHA256 calculated over plaintext PID XML and encrypted with session key.
- **Offline Aadhaar Processing**:
  - High-density 2D QR Code: Decompressed via zlib/gzip, delimited by `0xFF` byte separators, parsed without dynamic memory allocations.
  - Check-Digit: Dihedral Group $D_5$ Verhoeff algorithm.

### 2.3 Financial Switching: ISO 8583 & ISO 20022
- **ISO 8583 (Financial Transaction Card Originated Messages)**:
  - Wire Layout: 4-byte MTI (`0100` Auth Request, `0110` Auth Response, `0200` Financial Request, `0210` Financial Response).
  - Bitmaps: Primary Bitmap (64 bits / 8 bytes) and Secondary Bitmap (64 bits / 8 bytes).
  - Field Types: Fixed-length, LLVAR (2-digit length prefix), LLLVAR (3-digit length prefix), packed BCD numeric fields.
- **ISO 20022 (Financial Services Messaging)**:
  - Canonical Messages: `pacs.008.001.10` (Financial Institutional Customer Credit Transfer), `pacs.002.001.12` (Payment Status Report), `pain.001.001.11` (Customer Credit Transfer Initiation), `camt.053.001.10` (Bank-to-Customer Statement).
  - Zero-Copy Parsing: Parsed using bounded `ByteSlice` primitives without heap allocation.

### 2.4 Zerodha Kite Connect Trading Engine
- **REST Checksum**: `SHA-256(api_key + request_token + api_secret)`
- **Binary WebSocket Ticker Framing**:
  - 44-Byte LTP Packet: Instrument token (4B), Last Traded Price (4B).
  - 184-Byte Full Quote Packet: Instrument token, LTP, Last Traded Quantity, Average Traded Price, Volume, Buy/Sell Quantities, Open, High, Low, Close, and 120-byte Market Depth (5 bids and 5 asks of 12 bytes each).
  - Zero-Allocation Parser: Direct struct mapping over network packet slices with network-to-host endian conversion (`ntohl`).

---

## 3. RFC Standards & Cryptographic Specifications

- **RFC 5424**: The Syslog Protocol (Header, Structured Data `[id param="val"]`, MSG payload, microsecond ISO 8601 timestamps).
- **RFC 5905**: Network Time Protocol Version 4 (NTPv4: Protocol and Algorithms Specification).
- **RFC 7519**: JSON Web Token (JWT) architecture (Header.Payload.Signature).
- **RFC 8446**: The Transport Layer Security (TLS) Protocol Version 1.3.
- **RFC 5280**: Internet X.509 Public Key Infrastructure Certificate and Certificate Revocation List (CRL) Profile.
- **RFC 4122**: A Universally Unique IDentifier (UUID) URN Namespace.
- **FIPS PUB 180-4**: Secure Hash Standard (SHA-224, SHA-256, SHA-384, SHA-512).
- **FIPS PUB 197**: Advanced Encryption Standard (AES-128, AES-192, AES-256).
- **NIST SP 800-38D**: Recommendation for Block Cipher Modes of Operation: Galois/Counter Mode (GCM).

---

## 4. Model Context Protocol (MCP) Server Directory

Curated catalog of Model Context Protocol (MCP) server endpoints available for local systems integration:

| MCP Server Name | Source Package | Core Functionality |
|---|---|---|
| **MCP Filesystem** | `@modelcontextprotocol/server-filesystem` | Secure local file operations within authorized directory boundaries. |
| **MCP Git** | `modelcontextprotocol/servers/src/git` | Repository commit tracking, branch operations, diff inspection, and blame history. |
| **MCP SQLite** | `@modelcontextprotocol/server-sqlite` | Local zero-heap SQLite database querying, transaction execution, and schema inspection. |
| **MCP Fetch** | `@modelcontextprotocol/server-fetch` | HTTP fetching and HTML-to-markdown text extraction for external documentation ingestion. |
| **MCP Memory** | `@modelcontextprotocol/server-memory` | Persistent graph-based memory storage across development turns. |
| **MCP Burp Suite** | Community Security Extension | Automated security scanning and OWASP API security verification via Burp REST APIs. |

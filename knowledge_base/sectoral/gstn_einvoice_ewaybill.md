# Indian Taxation & Invoicing Architecture: GSTN, NIC e-Invoice & e-Way Bill

## Statutory & Regulatory Authority
- **Primary Legislation**: Central Goods and Services Tax Act, 2017 (CGST Act 2017, Act No. 12 of 2017) and corresponding State/UT GST Acts.
- **Operating Authorities**:
  - Goods and Services Tax Network (GSTN - `gst.gov.in`).
  - National Informatics Centre (NIC) - Operating e-Invoice (`einvoice1.gst.gov.in`) and e-Way Bill (`ewaybillgst.gov.in`) portals.
  - Central Board of Indirect Taxes and Customs (CBIC), Department of Revenue, Ministry of Finance.
- **Key Statutory Rules**:
  - Rule 48(4) of the CGST Rules, 2017: Mandatory preparation of invoice on the e-Invoice portal for designated classes of registered persons.
  - Rule 138 of the CGST Rules, 2017: Mandatory generation of e-Way Bill for movement of goods valued over ₹50,000.

---

## 1. GSTN Architecture & API Interfaces

### 1.1 Architecture & Gateway Integration Model
GSTN operates as a secure, distributed tax administration platform exposing standard RESTful interfaces to taxpayers via authorized **GST Suvidha Providers (GSPs)** and Application Service Providers (ASPs):

```
+-------------------------------------------------------------------------------------------------+
|                                 GSTN DATA FLOW ARCHITECTURE                                     |
+-------------------------------------------------------------------------------------------------+
| Enterprise ERP / Pure C Client  ──[Internal Transaction Data]                                  |
|                                         │                                                       |
|                                         ▼                                                       |
| ASP / GSP Gateway               ──[AES-256 Payload Encryption + HMAC-SHA256 Auth]                |
|                                         │                                                       |
|                                         ▼ (mTLS / HTTPS)                                        |
| GSTN Core Production Switch     ──[GSTR-1, GSTR-3B, GSTR-9 Returns Processing]                  |
+-------------------------------------------------------------------------------------------------+
```

### 1.2 Core Returns Interfaces
- **GSTR-1 (Outward Supplies)**: Detailed record of all outward sales, B2B invoices, B2C summaries, credit/debit notes, and exports.
- **GSTR-3B (Monthly Summary)**: Self-declared summary of inward and outward supplies, Input Tax Credit (ITC) claimed, and net tax liability settled.
- **GSTR-9 (Annual Return)**: Consolidated annual reconciliation matching audited financials with monthly filings.
- **Taxpayer Search API**: Public API endpoint `/commonapi/v0.3/search?action=TP&gstin={gstin}` returning legal name, trade name, registration status (Active/Suspended/Cancelled), constitution of business, and state/center jurisdiction.

### 1.3 Cryptographic Security Protocol
- **Transport**: Mandatory TLS 1.2 or TLS 1.3.
- **Session Key Generation**: Client generates an ephemeral 256-bit symmetric key (`AppKey`) using a cryptographically secure random number generator.
- **Envelope Encryption**: `AppKey` is encrypted with the GSTN Public X.509 Certificate (RSA-2048 / PKCS#1 v1.5) and sent in the HTTP header `auth-token`.
- **Payload Encryption**: Request JSON payloads are encrypted using AES-256 in Electronic Codebook (ECB) or Cipher Block Chaining (CBC) with PKCS#7 padding using `AppKey`.
- **HMAC Verification**: Message headers include `hmac` containing the SHA-256 HMAC of the plaintext JSON payload keyed with `AppKey`.

---

## 2. NIC e-Invoice System (Rule 48(4))

### 2.1 Legal Mandate & JSON Schema v1.1
Any registered taxpayer whose aggregate annual turnover in any preceding financial year from 2017-18 exceeds the statutory threshold (currently ₹5 Crore) must report all B2B invoices, export invoices, and credit/debit notes to the **Invoice Registration Portal (IRP)**.
- **Schema Reference**: e-Invoice JSON Schema v1.1 published by NIC.
- **Document Structure**:
  - `Version`: Schema version (e.g., `"1.1"`).
  - `TranDtls`: Tax Scheme (`"GST"`), Supply Type (`"B2B"`, `"SEZWP"`, `"SEZWOP"`, `"EXPWP"`, `"EXPWOP"`, `"DEXP"`).
  - `DocDtls`: Document Type (`"INV"`, `"CRN"`, `"DBN"`), Document Number, Document Date (`"DD/MM/YYYY"`).
  - `SellerDtls`: GSTIN, Legal Name, Address, State Code, PIN Code.
  - `BuyerDtls`: GSTIN, Legal Name, Place of Supply (`POS`), Address, PIN Code.
  - `ItemList`: Array of items containing HSN Code (6/8 digits), Quantity, Unit Price, Taxable Value, GST Rates (CGST, SGST, IGST, Cess).
  - `ValDtls`: Total Taxable Value, Total CGST/SGST/IGST, Round-off, Total Invoice Value.

### 2.2 SHA-256 Invoice Reference Number (IRN) Algorithm
The IRN is a unique **64-character lowercase hexadecimal hash** mathematically derived by hashing the concatenated canonical attributes of the invoice using SHA-256:

$$\text{IRN} = \text{SHA-256}(\text{SupplierGSTIN} + \text{FinYear} + \text{DocType} + \text{DocNum})$$

#### Field Formatting & Canonicalization Rules:
1. **SupplierGSTIN**: Exactly 15 uppercase alphanumeric characters (e.g., `27ABCDE1234F1Z5`).
2. **FinYear**: 4-digit starting year and 2-digit ending year formatted as `YYYY-YY` (e.g., `2023-24` for financial year April 1, 2023 to March 31, 2024).
3. **DocType**: Exactly 3 uppercase characters:
   - `INV`: Tax Invoice
   - `CRN`: Credit Note
   - `DBN`: Debit Note
4. **DocNum**: Document number stripped of leading/trailing spaces, converted to uppercase, preserving legal internal separators (`-`, `/`). Max length 16 characters.

#### Concrete Canonical Concatenation Example:
- Supplier GSTIN: `27ABCDE1234F1Z5`
- Financial Year: `2023-24`
- Document Type: `INV`
- Document Number: `INV/2023/0042`
- Concatenated Plaintext String:
  `27ABCDE1234F1Z52023-24INVINV/2023/0042`
- SHA-256 Hex Digest (64 characters):
  `a5aad43155b3be35c647e3b0d68262e9fefbaae136d3f644399945556c3bdbbe`

### 2.3 Signed QR Code Architecture & Verification
Upon successful registration, the IRP returns a **Signed QR Code** containing a compact JSON Web Token (JWT) digitally signed by NIC’s private key:
- **JWT Header**: `{"alg": "RS256", "typ": "JWT"}`
- **JWT Payload Parameters (9 Core Fields)**:
  1. `SellerGstin`: 15-character GSTIN of the supplier.
  2. `BuyerGstin`: 15-character GSTIN of the recipient (or `"URP"` for unregistered).
  3. `DocNo`: Document number.
  4. `DocTyp`: Document type (`"INV"`, `"CRN"`, `"DBN"`).
  5. `DocDt`: Document date in format `DD/MM/YYYY`.
  6. `TotInvVal`: Total invoice value formatted to 2 decimal places.
  7. `ItemCnt`: Total number of line items.
  8. `MainHsnCode`: Primary HSN code representing the largest value item.
  9. `Irn`: 64-character SHA-256 IRN hash.
- **Verification Workflow**:
  - The JWT is extracted and verified using NIC’s public X.509 certificate.
  - The offline scanner decodes the QR code without network connectivity to verify the invoice’s authenticity, preventing input tax credit fraud.

---

## 3. e-Way Bill System (Rule 138)

### 3.1 Statutory Generation Threshold
- **Mandate**: Mandatory for every movement of goods in a vehicle where consignment value exceeds **₹50,000** (or state-notified intra-state threshold, e.g., ₹1,00,000 in Maharashtra/Delhi for intra-state).
- **Consignment Value**: Includes invoice value + applicable CGST/SGST/IGST/Cess, net of any exempt supply value.

### 3.2 Document Structure: Part A & Part B
- **Part A (Consignment Information)**:
  - Supplier GSTIN & Recipient GSTIN.
  - Place of Dispatch PIN & Place of Delivery PIN.
  - Document Number & Document Date.
  - HSN Code (minimum 4 or 6 digits) & Consignment Value.
  - Reason for Transportation (Supply, Export/Import, Job Work, Exhibition, etc.).
- **Part B (Conveyance & Transport Details)**:
  - Transporter ID / Name.
  - Mode of Transportation (1=Road, 2=Rail, 3=Air, 4=Ship).
  - Vehicle Registration Number (for road transport) or Railway Receipt / Airway Bill / Bill of Lading Number.
  - *Note*: An e-Way Bill is valid for transit **only when Part B is fully populated**.

### 3.3 Validity Protocol & Distance Calculations (Rule 138(10))
The legal validity period of an e-Way Bill is mathematically linked to the transit distance:

| Cargo Category | Distance Criterion | Legal Validity Period |
|---|---|---|
| **Normal Cargo / General Freight** | Up to **200 km** | **1 Day** |
| | For every additional 200 km (or part thereof) | **+ 1 Additional Day** |
| **Over Dimensional Cargo (ODC) / Multimodal involving Ship** | Up to **20 km** | **1 Day** |
| | For every additional 20 km (or part thereof) | **+ 1 Additional Day** |

#### Mathematical Validity Calculation Formula:
For normal cargo:
$$\text{Validity Days} = \left\lceil \frac{\text{Distance in km}}{200} \right\rceil$$

For ODC cargo:
$$\text{Validity Days} = \left\lceil \frac{\text{Distance in km}}{20} \right\rceil$$

- **Midnight Expiration Rule**: The validity clock begins at the exact timestamp when Part B is first generated and expires at midnight (`23:59:59`) of the final validity day.
- **Extension Window**: Transporter may extend validity within **8 hours before** or **8 hours after** the expiry time if transit was interrupted due to natural calamity, vehicle breakdown, or traffic blockage.

---

## 4. Systems C Reference Implementation

```c
/* Pure C99/C11 IRN Hash Computation Structure */
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct {
    char supplier_gstin[16]; /* 15 chars + NUL */
    char fin_year[8];        /* "2023-24" + NUL */
    char doc_type[4];        /* "INV" / "CRN" / "DBN" + NUL */
    char doc_num[17];        /* Up to 16 chars + NUL */
} IrnInputParams;

/* Computes 64-char lowercase hexadecimal IRN hash into out_irn_hex (buffer >= 65 bytes) */
int compute_irn_hash(const IrnInputParams *params, char *out_irn_hex, size_t max_len);

/* Computes e-Way Bill validity days in pure integer arithmetic */
static inline uint32_t compute_eway_bill_validity_days(uint32_t distance_km, bool is_odc) {
    uint32_t divisor = is_odc ? 20U : 200U;
    if (distance_km == 0U) return 1U;
    return ((distance_km - 1U) / divisor) + 1U; /* Safe ceiling integer division without overflow */
}
```

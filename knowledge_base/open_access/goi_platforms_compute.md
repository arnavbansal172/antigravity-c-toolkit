# Government of India Open Digital Platforms, APIs & Compute Infrastructure

## Institutional Overview
This manual documents the primary digital platforms, open Application Programming Interfaces (APIs), open government datasets, language AI pipelines, and national supercomputing infrastructure established by the Ministry of Electronics and Information Technology (MeitY) and the Government of India.

---

## 1. API Setu: National API Exchange (`apisetu.gov.in`)

### 1.1 Governance & Architecture
- **Operating Body**: National e-Governance Division (NeGD), MeitY, Government of India.
- **Purpose**: Unified open platform to discover, consume, and publish open e-governance APIs across Central and State government departments.
- **Specification Standard**: Built upon **OpenAPI 3.0 (OAS 3.0) / Swagger** schema specifications.

### 1.2 Security & Authentication Protocol
- **Transport Layer**: Mandatory TLS 1.3 with strong cipher suites (`TLS_AES_256_GCM_SHA384`).
- **Mutual Authentication (mTLS)**: Production gateways mandate client-side X.509 certificate exchange.
- **OAuth 2.0 Integration**:
  - *Grant Types*: `client_credentials` for machine-to-machine background daemons; `authorization_code` with PKCE for user-facing applications.
  - *Token Endpoint*: `POST /oauth/token` with HMAC-SHA256 client assertions.
  - *Access Token*: Cryptographically signed JSON Web Token (JWT) with 15-minute expiration window.
- **Key Sovereign API Catalogs**:
  - Transport: Vahan (Vehicle registration details) and Sarathi (Driving licenses).
  - Education: CBSE board certificates, National Academic Depository (NAD).
  - Civil Registration: Birth and death registration records.
  - Social Welfare: PDS Ration Card databases and PM-KISAN verification.

---

## 2. DigiLocker: Sovereign Digital Document Repository (`digilocker.gov.in`)

### 2.1 Statutory Foundation & Legal Equivalence
- **Statutory Authority**: Rule 9A of the Information Technology (Preservation and Retention of Information by Intermediaries Providing Digital Locker Facilities) Rules, 2016, notified under Section 67C and Section 87 of the Information Technology Act, 2000.
- **Legal Equivalence**: Under Rule 9A(5), issued electronic documents available via DigiLocker are treated at par with original physical documents under Indian law.

### 2.2 Sovereign Document URI Schema
Every document issued into DigiLocker is uniquely addressed using a structured Uniform Resource Identifier (URI):
`in.gov.<issuer_id>-<doc_type>-<unique_doc_id>`

```
  i n . g o v . t r a n s p o r t - V H R C G - M H 0 1 A B 1 2 3 4
  ───────────┬─────────────── ──┬── ─────────┬───────────────
      Issuer Identifier      Doc Type       Unique Document ID
   (Ministry of Transport)  (Vehicle RC)  (Registration Number)
```
- **Structure**:
  - `in.gov.<issuer_id>`: Registered unique namespace of the issuing authority.
  - `<doc_type>`: 5-character standardized document category string (e.g., `DRVLC` for Driving License, `VHRCE` for Vehicle RC, `CLASS-X` for 10th marksheet).
  - `<unique_doc_id>`: Canonical primary identifier issued by the originating department.

### 2.3 Requester API & XML-DSig Verification
- **Request Endpoint**: `POST /public/oauth2/1/xml/doc`
- **Response Format**: Canonical XML containing the structured document metadata wrapped in a W3C XML Signature (`<Signature>` element with `<SignedInfo>`, `<SignatureValue>`, and `<KeyInfo>`).
- **Verification Workflow**:
  1. The client parses the XML document envelope without executing external DTD entities.
  2. The SHA-256 digest of `<SignedInfo>` is calculated.
  3. The RSA signature is verified against the Issuer's public X.509 certificate issued by a licensed Controller of Certifying Authorities (CCA) Certifying Authority.

---

## 3. Open Government Data Platform (`data.gov.in`)

### 3.1 National Policy & Framework
- **Statutory Framework**: National Data Sharing and Accessibility Policy (NDSAP), Gazette of India Notification dated March 2012.
- **Operating Agency**: National Informatics Centre (NIC), MeitY.
- **Core Technology**: Comprehensive Knowledge Archive Network (CKAN) platform exposing open RESTful APIs.

### 3.2 Automated Ingestion & REST Endpoints
- **Dataset Discovery Endpoint**: `https://api.data.gov.in/v2/catalog/search`
- **Datastore Query Endpoint**: `https://api.data.gov.in/resource/{resource_id}?api-key={api_key}&format=json&limit=100&offset=0`
- **Query Filters**: Supports SQL-like query parameters (`filters[state]=Maharashtra`, `sort[timestamp]=desc`).
- **Response Structure**: Machine-readable JSON array of records with standard column schemas, eliminating proprietary binary data formats.

---

## 4. Bhashini: National Language Translation Mission (`bhashini.gov.in`)

### 4.1 Mission Overview & The ULCA Architecture
- **Nodal Mission**: National Language Translation Mission (NLTM) - Bhashini, MeitY.
- **Architecture**: Unified Language Contribution Architecture (ULCA), establishing open-source datasets, models, and unified inference APIs across all **22 languages specified in the Eighth Schedule to the Constitution of India**.

### 4.2 Unified Inference API (`/services/inference/pipeline`)
Bhashini provides a single, high-throughput unified inference pipeline endpoint handling four distinct linguistic AI modalities:
1. **ASR (Automatic Speech Recognition)**: Speech-to-text transcription for Indian languages and accents.
2. **NMT (Neural Machine Translation)**: Bidirectional text translation between Indian languages and English.
3. **TTS (Text-to-Speech)**: High-quality natural voice synthesis with male/female pitch models.
4. **OCR (Optical Character Recognition)**: Extraction of text from scanned printed or handwritten documents across Indian scripts (Devanagari, Dravidian, Gurmukhi, Bengali-Assamese, etc.).

### 4.3 Pipeline Request JSON Schema
```json
{
  "pipelineTasks": [
    {
      "taskType": "translation",
      "config": {
        "language": {
          "sourceLanguage": "en",
          "targetLanguage": "hi"
        }
      }
    }
  ],
  "inputData": {
    "input": [
      {
        "source": "Digital India is transforming sovereign digital governance."
      }
    ]
  }
}
```

---

## 5. Sovereign Compute & Supercomputing Resources

### 5.1 The IndiaAI Mission Compute Portal
- **Budgetary Allocation**: **₹10,372 Crore** approved by the Union Cabinet in March 2024.
- **Compute Infrastructure**: Democratization of AI computing via a centralized public-private partnership creating an aggregate cluster of **10,000+ enterprise GPUs** (NVIDIA H100, L40S, and indigenous accelerator equivalents).
- **Access Model**:
  - Cloud-based compute access portal for Indian AI startups, researchers, and MSMEs.
  - Subsidized vouchers covering 50% to 100% of GPU compute costs for approved national research proposals.
  - Priority access for sovereign foundation models trained on Indian linguistic and cultural datasets.

### 5.2 AIRAWAT AI Supercomputer (`airawat-psai.cdac.in`)
- **Facility**: Centre for Development of Advanced Computing (C-DAC), Pune.
- **National Ranking**: Ranked #75 in the global Top500 Supercomputers (June 2023 list), and recognized as India’s fastest AI supercomputing installation.
- **Compute Specifications**:
  - Sustained Linpack Performance: **8.5 PFLOPS**.
  - AI Peak Theoretical Performance: **200 PFLOPS**.
  - Interconnect: High-speed InfiniBand HDR / NDR networking.
- **National Supercomputing Mission (NSM)**:
  - Joint initiative of the Department of Science and Technology (DST) and MeitY.
  - Research proposals are submitted via the NSM portal for compute time allocation in molecular dynamics, aerodynamic simulations, weather forecasting, and cryptographic analysis.

### 5.3 AICTE & MeitY Cloud Compute Grants
- Specialized institutional compute allocations granted to accredited university engineering laboratories and startups for low-latency edge computing and machine learning research.

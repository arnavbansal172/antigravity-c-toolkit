---
name: deep-spec-analyzer
description: Procedural method for dissecting primary technical standards, binary wire protocols, XML/JSON schemas, cryptographic trust blocks, and API contracts into C99/C11 types without omitting data fields.
---

# Deep Technical Specification Analyzer

## Core Procedural Workflow
When analyzing any technical standard, API specification, or wire protocol:

1. **Primary Source Ingestion**:
   - Obtain the official RFC, Gazette notification, circular, or schema definition.
   - Do not rely on high-level blogs or generic summaries.
2. **Byte-Level Dissection**:
   - Extract exact field names, data types, bit/byte lengths, endianness, and padding requirements.
   - For binary protocols (e.g., ISO 8583, Kite Connect binary stream, raw sockets): Map every field to fixed-width integers (`uint8_t`, `uint16_t`, `uint32_t`, `uint64_t`) with `__attribute__((packed))` where appropriate.
   - For XML/JSON protocols (e.g., UPI 2.0 `ReqPay`/`RespPay`, Aadhaar Auth 2.5): Map every XML node, attribute, and nested element to C bounded structs.
3. **Cryptographic Flow Tracing**:
   - Identify signature algorithms (e.g. RSA-2048, SHA-256, AES-256-GCM).
   - Trace key lifecycle: Key generation, public key certificates, private key isolation (HSM / secure element), and salt/HMAC concatenation sequences.
4. **Error & Boundary Mapping**:
   - Enumerate all error codes, rejection reasons, timeouts, and edge cases.

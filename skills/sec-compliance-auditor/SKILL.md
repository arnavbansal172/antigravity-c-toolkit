---
name: sec-compliance-auditor
description: Rule-by-rule auditing and enforcement for pure C code against SEI CERT C, MISRA C:2012/2023, NIST SP 800-218 (SSDF), and memory safety hardening standards.
---

# Security & Compliance Auditor for Systems C

## Core Auditing Standards
Every C module, parser, and daemon written in this workspace must be evaluated against this checklist:

### 1. SEI CERT C Coding Standard
- **STR (Strings)**: No raw null-terminated string functions (`strcpy`, `strcat`, `sprintf`, `strlen`). Use length-prefixed `ByteSlice` with explicit byte limits.
- **MEM (Memory)**: Zero runtime dynamic allocation in request/packet handling loops. Use pre-allocated Arena allocators or static stack buffers.
- **INT (Integers)**: All pointer arithmetic and size calculations must use overflow-checked arithmetic (`__builtin_add_overflow`, `__builtin_mul_overflow`).
- **EXP (Expressions)**: Avoid side effects in expressions and undefined sequencing.
- **FIO (File I/O)**: Atomic write-and-rename pattern (`fsync`, temp file, rename) for crash resilience on battery-less mains power.

### 2. MISRA C:2012 / C:2023 Compliance
- Rule 10.x: Strict type conversions; explicit casts on all arithmetic conversions.
- Rule 11.x: No conversions between pointers and integers except in low-level hardware MMIO.
- Rule 17.x: No recursive function calls.
- Rule 21.x: Standard library restriction: No standard heap management (`malloc`, `calloc`, `realloc`, `free`) in production runtime code.

### 3. Compiler Hardening Verification
- Ensure `-Wall -Wextra -Werror -Wconversion -Wshadow -Wpedantic` is present in `CFLAGS`.
- Verify binary defenses: `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fPIE -pie -Wl,-z,relro,-z,now`.

# Workspace Instructions & Memory for Antigravity

## 1. Absolute Rule: Pure C Only For All Projects
* **Language Requirement:** Whenever the user asks to develop, create, or build any software, utility, tool, library, engine, or project, **IT MUST BE WRITTEN EXCLUSIVELY IN PURE C** (standard C99/C11, built from scratch with clean Makefiles, strict compiler flags `-Wall -Wextra -Werror -O2`, and zero high-level scripting or runtime dependencies like Python or Node unless explicitly commanded).
* **Compiler & Toolchain:** Native GCC on Linux x86_64 (Tiger Lake AVX2/AVX-512). Full defense-in-depth hardening flags: `-D_FORTIFY_SOURCE=3 -fstack-protector-strong -ftrivial-auto-var-init=zero -fstack-clash-protection -fPIE -pie -Wl,-z,relro,-z,now`.
* **Zero-Placeholder Mandate:** Strict prohibition of placeholder code (`// TODO`, `/* add logic here */`, incomplete stubs). All headers, structs, and routines must be fully implemented, compilable under `-Wall -Wextra -Werror`, and self-contained.
* **Version Control:** Initialize every new project as a clean Git repository, keep clean commits, provide a comprehensive README.md, and ensure it is ready to save/push to GitHub.

## 2. Hardware Truth: Huawei 4G USB Dongle (E3372h-607)
* **Model & Silicon:** Huawei E3372h-607 (Board: `CL2E3372HM Ver.A`), HiSilicon Balong V7R11 SoC (ARM Cortex-A9 App Core + Cortex-R4 Baseband DSP), 128 MB NAND flash, Stick Mode firmware `21.200.07.00.00`.
* **Carrier Lock:** Factory Unlocked (`^CARDLOCK: 2,10,0`).
* **LTE Bands:** Cat 4 (B1, B3, B7, B8, B28, B40).
* **Wi-Fi Reality:** The E3372h contains **NO on-board 802.11 Wi-Fi radio and NO Wi-Fi antenna** (unlike the E8372 "Wingle"). It cannot broadcast a Wi-Fi hotspot from a wall charger alone. Hotspot sharing requires a host with a Wi-Fi chip (laptop Mobile Hotspot or a paired $15 Raspberry Pi Zero 2 W / OpenWrt pocket router).
* **Flash Caution:** Never blindly wipe internal NAND flash partitions (`xloader`, `fastboot`, `zImage`, `rootfs`, `NVRAM`/`OEMINFO` / `mtd3`). Partition `mtd3` stores the factory analog RF calibration matrix; wiping will permanently destroy RF operation and hard-brick the device. Prohibit raw MTD access and firmware-flashing AT commands (`AT^GODLOAD`, `AT^NVWREX`, `AT^FLASH`, `DATALOCK`).

## 3. Persistent Memory File
* Consult `file:///home/randombro/MEMORY.md` for in-depth documentation, host hardware logs, 63-feature master matrices, and wire protocol definitions.

## 4. Dedicated C Engineering Skills (Located in `~/.gemini/skills/` & `~/.agents/skills/`)
* `linux-kernel-dev`: Linux kernel modules, kbuild, drivers, netlink, eBPF in pure C.
* `bluetooth-c-dev`: Linux BlueZ, `AF_BLUETOOTH`, HCI, L2CAP, RFCOMM sockets in C.
* `wifi-nl80211-c`: Wireless subsystem, `nl80211`, `cfg80211`, Netlink sockets in C.
* `os-dev-scratch`: Bare-metal OS, x86/ARM bootloaders, freestanding C, GDT/IDT/paging.
* `ai-ml-c-engine`: Pure C neural networks, `llama2.c`, `llm.c`, tensor math from scratch.
* `games-c-dev`: Pure C game development, Raylib, SDL2/SDL3, software rasterizers.
* `deep-spec-analyzer`: Automated extraction of schemas, packet layouts, and API contracts from primary technical documents into pure C structures.
* `sec-compliance-auditor`: Direct rule-by-rule mapping and auditing of C code against MISRA C:2012/2023, SEI CERT C, and NIST SP 800-218 SSDF.
* `protocol-fsm-generator`: Modeling and validating non-blocking network, cellular AT, and payment protocol Finite State Machines.
* `web-automation-c`: Stealth web automation, anti-bot evasion, zero-mouse extraction (ai-search, ai-fetch), and deterministic interaction caching in pure C.

## 5. Hardened Systems C Knowledge Base
* Consult `file:///home/randombro/knowledge_base/README.md` for production-grade memory safety architectures, raw socket networking, hardware MMIO, zero-heap AI tensor engines, statutory compliance matrices, and national archives.
* Consult `file:///home/randombro/knowledge_base/web_automation/README.md` for the direct web automation, stealth anti-bot evasion, and deterministic interaction caching subsystem.

## 6. Host Hardware Specifications & Crash-Resilient Persistence
* **Host Processor:** 11th Gen Intel Core i3-1125G4 (Tiger Lake, AVX2, AVX-512, VNNI). All tasks execute 100% locally with zero cloud dependencies.
* **Memory Architecture:** 8 GB Total (~4.9 GB available ceiling). Strict zero-heap memory model: bump-pointer arena allocators (`Arena` in `sys_core.h`), length-prefixed slices (`ByteSlice`), and circular ring buffers. Zero dynamic heap allocation (`malloc`/`free`) in wire parsers or hot paths.
* **Power Supply Reality:** Operating 24/7 on direct A/C mains with **NO BATTERY PRESENT**. Instantaneous power drop risk demands crash-resilient persistence:
  - All state updates must implement power-safe atomic write-rename (`atomic_write_rename` with directory `fsync`).
  - Transactional logging must use Write-Ahead Logging (`sys_wal.h`) with CRC-32/Fletcher-32 checksums and torn-write auto-recovery.

## 7. Common Quality Gate & Verification Commands
* `make test` — Compile and run hardened unit test suite.
* `make sast` — Run native GCC static analyzer with MITRE CWE diagnostics.
* `make sanitize` — Compile and run tests under AddressSanitizer and UndefinedBehaviorSanitizer.
* `make check-dongle-safety` — Audit codebase against forbidden flash/MTD write commands.
* `make check` — Run full quality gate (dongle safety, SAST, sanitizers, and tests).
* `./bin/e2e_test_runner --all` — Run Dual Track opaque-box E2E test suite (107/107 tests passing).

## 8. Web Automation & Autonomous Agent Direct Interaction Mandate
* **Zero-Exploratory Policy:** Whenever the user asks to browse, search, scrape, test, or interact with any web application (e.g. e-commerce shopping, documentation research, API testing), the agent (AGY, Gemini, Antigravity) must never perform unguided, multi-turn visual browser scraping that burns excessive AI credits.
* **Direct Tier 0 Extraction First:**
  - For web search queries: Execute [`ai-search "<query>"`](file:///home/randombro/.local/bin/ai-search) to receive clean, structured JSON search results directly (< 800ms, zero browser overhead, zero CAPTCHA).
  - For page reading & article extraction: Execute [`ai-fetch <url>`](file:///home/randombro/.local/bin/ai-fetch) to extract clean Markdown directly (< 500ms, zero DOM/GPU rendering).
* **Deterministic Tier 1 Cached Workflows:**
  - Before interacting with dynamic web services or shopping sites, consult [`/home/randombro/knowledge_base/web_automation/workflows/`](file:///home/randombro/knowledge_base/web_automation/workflows/).
  - If a cached action workflow exists (e.g. `ecommerce_amazon_search_cart.json`), execute directly using the pre-compiled 4-tier selector hierarchy (`ID/data-attr` -> `ARIA role/label` -> `CSS` -> `XPath`).
  - When encountering a new web service: Record the verified selectors, checkpoints, and action trees into `/home/randombro/knowledge_base/web_automation/workflows/<domain>_<task>.json` following [`schemas/web_action_schema.json`](file:///home/randombro/knowledge_base/web_automation/schemas/web_action_schema.json) so the agent never explores again.
* **Stealth Tier 2 Browser Execution:**
  - When synthetic DOM events or headless browser control is required, connect via `--autoConnect` to the active Chrome daemon (`ai-browser start`) using Chrome DevTools MCP or Playwright MCP with `--disable-blink-features=AutomationControlled` to prevent `navigator.webdriver` bot detection.
* **Golden Boundary Checkout Safety Gate:**
  - The agent is strictly prohibited from submitting final financial purchases or one-click orders autonomously. It must halt at the cart/review checkpoint, summarize the line items and subtotal, and require explicit human confirmation.

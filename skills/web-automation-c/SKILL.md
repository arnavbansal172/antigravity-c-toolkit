---
name: web-automation-c
description: Autonomous stealth web automation, anti-bot evasion, zero-mouse extraction (ai-search, ai-fetch), and deterministic interaction caching in pure C. Use whenever the user asks to browse, search, test, scrape, shop, or automate any web task with minimal AI credits.
---

# Autonomous Web Automation, Anti-Bot Evasion & Interaction Caching Skill

This skill governs how AI agents (Antigravity, Gemini, AGY) interact with the live web, execute search queries, scrape content, and perform e-commerce workflows without human intervention, without visual mouse emulation, and with $\ge 99\%$ token credit minimization.

---

## 1. Zero-Exploratory & Token Minimization Principles
* **Never perform blind exploratory browser scraping**: Traditional multi-turn visual browser scraping induces quadratic $O(N^2)$ context growth, consuming 300,000+ tokens and triggering anti-bot challenges.
* **Direct Tier 0 Extraction First**:
  - **Web Search**: Run `ai-search "<query>"` to retrieve clean, structured JSON search results directly (< 800ms, zero browser overhead, zero CAPTCHA).
  - **Page Reading & Document Extraction**: Run `ai-fetch <url>` to extract clean Markdown directly (< 500ms, zero DOM/GPU rendering).
* **Deterministic Tier 1 Cached Execution**:
  - Before interacting with any dynamic website or shopping portal, consult `/home/randombro/knowledge_base/web_automation/workflows/`.
  - If a cached action workflow exists (e.g. `ecommerce_amazon_search_cart.json`), execute directly using the pre-compiled 4-tier selector hierarchy (`ID/data-attr` -> `ARIA role/label` -> `CSS` -> `XPath`).
  - When encountering a new web service: Record the verified selectors, checkpoints, and action trees into `/home/randombro/knowledge_base/web_automation/workflows/<domain>_<task>.json` following `schemas/web_action_schema.json` so the agent never explores again.

---

## 2. Stealth Anti-Bot & Headless Execution Rules
When synthetic DOM events or headless browser automation is required:
1. **Ensure Local Chrome Daemon is Active**: Run `ai-browser start`.
2. **Anti-Detection Parameters**:
   - Chrome must run with `--disable-blink-features=AutomationControlled` to eliminate `navigator.webdriver`.
   - The User-Agent string must match the exact Chrome binary version (Chrome 158) to eliminate `Sec-CH-UA` Client Hints mismatch.
3. **Dual MCP Binding**: Connect via `--autoConnect` to the active `DevToolsActivePort` rather than spawning unhardened child processes.
4. **Synthetic Event Dispatch**: Target accessibility roles (`getByRole`, `fill()`, `press('Enter')`) rather than simulating pixel-based mouse coordinates `(x, y)`.

---

## 3. Pure C11 Caching Engine & Host Alignment
* **Engine Core**: Use `/home/randombro/knowledge_base/web_automation/include/web_cache.h` and `libweb_cache.a`.
* **Zero-Heap Model**: All AST parsing and state transitions execute within monotonic bump-pointer `Arena` memory blocks. Zero dynamic heap allocation (`malloc`/`free`) in hot paths.
* **Crash Resilience**: State updates must use `atomic_write_rename` with directory `fsync` to survive instantaneous power loss on battery-less mains.
* **Integrity Validation**: Workflows are verified with IEEE 802.3 CRC-32 checksums before execution.

---

## 4. Golden Boundary Checkout Safety Gate
* **Absolute Purchase Prohibition**: The agent is strictly prohibited from autonomously clicking the final purchase/one-click order button on any shopping site.
* **Mandatory Review Checkpoint**: The agent must halt at the final cart/checkout review state, output the line items, quantities, and calculated subtotal, and wait for explicit human authorization.

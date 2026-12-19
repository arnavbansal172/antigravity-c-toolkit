# Antigravity C Toolkit (`antigravity-c-toolkit`)

A curated, open-source toolkit for **Pure C99/C11 systems engineering** with **Google Antigravity (`agy`)**, combining reusable AI engineering skills, a hardened systems C knowledge base, workspace rules, and reproducible MCP configurations.

## Repository Structure

```text
├── skills/           # 10 specialized Pure C engineering skills (SKILL.md)
├── knowledge_base/   # Memory safety, raw sockets, MMIO, AI tensors, statutory & web automation docs
├── rules/            # Global workspace rules (GEMINI.md) & sanitized architecture memory (MEMORY.md)
├── mcp/              # Sanitized MCP configuration template (GitHub, Chrome DevTools, Playwright)
├── scripts/setup.sh  # Local environment setup script
├── CONTRIBUTING.md   # Contribution & Pure C quality guidelines
├── SECURITY.md       # Security & vulnerability disclosure policy
└── CHANGELOG.md      # Semantic version history
```

## Included Skills (`skills/`)
- `ai-ml-c-engine` — Pure C neural networks, transformers, and SIMD tensor math
- `bluetooth-c-dev` — Linux BlueZ, `AF_BLUETOOTH`, HCI, L2CAP, RFCOMM in pure C
- `deep-spec-analyzer` — Dissecting wire protocols, XML/JSON schemas, and specs into C11 types
- `games-c-dev` — Pure C game engines, Raylib/SDL, and software rasterizers
- `linux-kernel-dev` — Linux kernel modules, kbuild, Netlink, and eBPF in C
- `os-dev-scratch` — Freestanding C/asm bootloaders, GDT/IDT, paging, and hardware init
- `protocol-fsm-generator` — Non-blocking deterministic FSMs for network/payment/AT protocols
- `sec-compliance-auditor` — Auditing C code against SEI CERT C, MISRA C:2012/2023, and NIST SSDF
- `web-automation-c` — Zero-mouse extraction (`ai-search`, `ai-fetch`) and cached browser workflows
- `wifi-nl80211-c` — Generic Netlink (`nl80211`), `cfg80211`, and raw 802.11 frame control in C

## Quick Setup

```bash
git clone https://github.com/arnavbansal172/antigravity-c-toolkit.git
cd antigravity-c-toolkit
./scripts/setup.sh
```

### Setting up GitHub MCP with `agy`
1. Install `gh` and `github-mcp-server` into `~/.local/bin`.
2. Authenticate `gh` and link Git credentials:
   ```bash
   gh auth login --hostname github.com --git-protocol https --web --scopes repo,workflow,read:org,gist
   gh auth setup-git
   ```
3. Register the GitHub MCP server in `agy`:
   ```bash
   agy mcp add github "$HOME/.local/bin/github-mcp-server" stdio \
     --toolsets=context,repos,git,issues,pull_requests,actions,gists,labels,users,orgs
   ```

## Versioning & Contributions
See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md), and [CHANGELOG.md](CHANGELOG.md). Released under the [MIT License](LICENSE).

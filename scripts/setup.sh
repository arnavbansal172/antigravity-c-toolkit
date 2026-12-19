#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

mkdir -p "$HOME/.gemini/skills" "$HOME/.gemini/config"

echo "[1/4] Installing custom Pure C skills into ~/.gemini/skills..."
cp -r "$REPO_ROOT/skills/"* "$HOME/.gemini/skills/"

echo "[2/4] Installing knowledge base into ~/knowledge_base..."
mkdir -p "$HOME/knowledge_base"
cp -r "$REPO_ROOT/knowledge_base/"* "$HOME/knowledge_base/"

echo "[3/4] Installing workspace rules (GEMINI.md)..."
cp "$REPO_ROOT/rules/GEMINI.md" "$HOME/GEMINI.md"

echo "[4/4] MCP setup reminder:"
echo "  - Install GitHub CLI (gh) and github-mcp-server into ~/.local/bin"
echo "  - Authenticate with: gh auth login -h github.com -p https -w && gh auth setup-git"
echo "  - Register GitHub MCP: agy mcp add github \$HOME/.local/bin/github-mcp-server stdio --toolsets=context,repos,git,issues,pull_requests,actions,gists,labels,users,orgs"
echo "  - Reference MCP config: $REPO_ROOT/mcp/mcp_config.example.json"
echo "Done!"

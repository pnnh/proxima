<!-- BEGIN CODEBASE MEMORY INTEGRATION -->

## Codebase Intelligence Rules

This project uses:
- **IDE native semantic / workspace indexing** (natural language search, embeddings, language server features)
- **codebase-memory-mcp** (persistent Tree-sitter knowledge graph via MCP)

**Supported in**: VS Code, Cursor, Claude Code, Zed, JetBrains, Aider, and other MCP-compatible agents.

### Mandatory Practices

1. **Session Start**
   - Confirm IDE semantic indexing / language server is active and up-to-date.
   - Ensure `codebase-memory-mcp` server is running and connected via MCP.
   - Run any required indexing commands if the graph is stale.

2. **Exploration Strategy (Priority Order)**
   - Structural queries (functions, call graphs, types, routes, dependencies): **优先使用 codebase-memory-mcp tools**.
   - Natural language / high-level search: Use IDE built-in semantic indexing.
   - Fall back to grep/read **only** when both tools cannot answer.
   - Always prefer graph queries to minimize tokens and improve accuracy.

3. **Memory Management**
   - Persist important architecture decisions, patterns, and discoveries via MCP tools.
   - Never rely solely on in-context memory — always reinforce key learnings into the knowledge graph.
   - At session end: summarize and store critical context.

4. **Tool Usage Rules**
   - Combine both tools: IDE semantic index for quick discovery + knowledge graph for deep structural analysis.
   - Use MCP tool calls whenever available in your current IDE/agent.

## Indexing Performance (PROXIMA 项目)

- First-time index can take 5-20 minutes due to large dependencies.
- Always use: `--memory-budget 4096 --workers 4`
- Create `.cbmignore` in root with heavy exclusions:

node_modules/
dist/
build/
target/
*.onnx
*.pt
*.bin
logs/
*.log
text- Run indexing with: `codebase-memory-mcp index --force --memory-budget 4096 --workers 4`

**Goal**: Achieve maximum efficiency and structural understanding across any IDE.

<!-- END CODEBASE MEMORY INTEGRATION -->
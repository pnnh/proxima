<!-- BEGIN CODEBASE MEMORY INTEGRATION -->

## Codebase Intelligence Rules

This project uses:

- **IDE native semantic / workspace indexing** (natural language search, embeddings, language server features)
- **codebase-memory-mcp** (persistent Tree-sitter knowledge graph via MCP)

**Supported in**: VS Code, Cursor, Claude Code, Zed, JetBrains, Aider, and other MCP-compatible agents.

### Mandatory Practices

1. **Session Start**
   - Confirm IDE semantic indexing / language server is active and up-to-date.
   - Ensure `codebase-memory-mcp` is running and connected via MCP.
   - Check indexing status via MCP tool `index_status`. If stale, trigger update (see Indexing section below).

2. **Exploration Strategy (Priority Order)**
   - Structural queries (functions, call graphs, types, routes, dependencies): **优先使用 codebase-memory-mcp tools** (`search_graph`, `trace_path`, `get_architecture`, etc.).
   - Natural language / high-level search: Use IDE built-in semantic indexing.
   - Fall back to grep/read **only** when both tools cannot answer.
   - Always prefer graph queries to minimize tokens and improve accuracy.
   - In thinking: explicitly state "Using codebase-memory-mcp because..."

3. **Memory Management**
   - Persist architectural decisions via `manage_adr` MCP tool (purpose-built for Architecture Decision Records).
   - Persist session notes, discoveries, and patterns via `bd remember` (Beads owns freeform memory).
   - codebase-memory-mcp stores **code structure only** — do not use it as a general notepad.
   - At session end: summarize and store critical context using the appropriate tool.

4. **Tool Usage Rules**
   - Combine both tools: IDE semantic index for quick discovery + knowledge graph for deep structural analysis.
   - Use MCP tool calls whenever available in your current IDE/agent.

## Indexing (PROXIMA Project)

- With `.cbmignore` properly configured, indexing is extremely fast (467 source files).
- **Trigger one-shot index** (CLI mode):

  ```bash
  codebase-memory-mcp cli index_repository '{"repo_path": "."}'
  ```

Do NOT run codebase-memory-mcp index — it starts MCP server mode and blocks.
Use .cbmignore (with leading / anchors) to exclude heavy directories: build/, vcpkg_installed/, node_modules/, target/, etc.
Auto-sync is enabled after successful indexing. If you add large files or directories, re-run the one-shot index command.

<!-- END CODEBASE MEMORY INTEGRATION -->
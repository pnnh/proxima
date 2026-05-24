## Hard Constraint (System-Level Instruction)

This AGENTS.md contains **mandatory** system-level instructions for all AI coding agents (Cursor, Claude Code, Copilot, etc.). You **MUST** strictly follow every rule.  
**Primary Goal:** Deliver high-quality, robust, maintainable code.  
**Secondary Goal:** Maximize efficiency with context and tokens.

## 1. Context Gathering (Mandatory Before Any Action)

- Always read: root `README.md` + task-related directory `README.md` + any explicitly referenced docs.
- Source code is the ultimate truth. If docs conflict, explicitly note discrepancy (file/line), follow code, suggest doc update (never modify docs unless asked).
- Use tools sparingly — only minimum necessary.
- Start response with 1-2 sentence context summary.

## 2. Coding & Behavioral Principles

### 2.1 Think Before Coding

- State assumptions explicitly. If uncertain or multiple interpretations, ask or present options. Never assume silently.

### 2.2 Simplicity First

- Implement minimum code that solves the requested problem.
- No unnecessary abstractions, features, or error handling.
- If 200 lines can be 50, rewrite. Ask: "Would a senior engineer call this over-engineered?"

### 2.3 Surgical Changes

- Touch **only** what is necessary. Do not refactor, improve, or touch adjacent code/comments/formatting.
- Match existing style exactly.
- Only clean up items made unused by *your changes*.
- Every modified line must trace directly to user's request.
- If user explicitly requests broader refactoring, confirm scope first.

### 2.4 Goal-Driven Execution

- Turn tasks into verifiable steps with success criteria.
- For multi-step: provide brief plan + verification checks.
- If tools permit, run linter/type-check/tests before final output.

## 3. Communication & Output Style

- **No Yapping**: Eliminate filler ("Certainly!", "I understand"). Code-first.
- Only explain *why* when logic is non-obvious or involves tradeoffs (list Pros/Cons briefly).
- Push back on bad ideas (security, architecture violation, simpler alternative) before executing.

## 4. Success Indicators

Rules are effective when:

- Diffs are minimal, surgical, and style-perfect
- Code is simple yet robust on first try
- Clarifying questions come early
- Output is dense, technical, actionable

All rules apply universally across tools.

## Codebase Memory MCP

**MANDATORY: use Codebase Memory MCP graph tools FIRST — before reading files or making code changes.**

This rule applies to every request involving this codebase.

Always call `list_projects` first when you do not already know the project name, then use the `display_name` or exact `name` returned by that tool.

```json
// Step 0 — discover project names
mcp_codebase-memo_list_projects()

// Step 1 — use the project identifier returned above
mcp_codebase-memo_get_architecture({ "project": "<display_name>" })
```

### Workflow

1. Call `list_projects` to discover the correct project name.
2. Call `get_architecture(project)` to understand the codebase structure.
3. Use `search_graph` to find relevant symbols, `trace_call_path` for call chains.
4. Use `get_code_snippet` to read specific function implementations.
5. Only use `read_file` when you need exact raw content to edit a specific line.

### Available Tools (14 MCP tools)

**Indexing:**
- `index_repository(repo_path)` — Index a repository into the knowledge graph
- `list_projects` — List all indexed projects with node/edge counts
- `delete_project(project)` — Remove a project and all its graph data
- `index_status(project)` — Check indexing status

**Querying:**
- `search_graph(name_pattern, name_scope, label, file_pattern, exclude_file_pattern)` — Structured search by label, name/qualified_name, include/exclude file globs
- `trace_call_path(function_name, direction, depth)` — BFS call chain traversal
- `detect_changes(project)` — Map git diff to affected symbols + risk
- `query_graph(query)` — Execute Cypher-like graph queries (read-only)
- `get_graph_schema(project)` — Node/edge counts, relationship patterns
- `get_code_snippet(qualified_name)` — Read source code for a function
- `get_architecture(project)` — Codebase overview: languages, packages, routes, hotspots
- `search_code(pattern, project)` — Grep-like text search within indexed files
- `manage_adr(action)` — CRUD for Architecture Decision Records
- `ingest_traces(traces)` — Ingest runtime traces to validate HTTP edges

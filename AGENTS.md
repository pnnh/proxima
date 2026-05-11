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

<!-- BEGIN BEADS INTEGRATION v:1 profile:minimal hash:7510c1e2 -->
## Beads Issue Tracker

This project uses **bd (beads)** for issue tracking. Run `bd prime` to see full workflow context and commands.

### Quick Reference

```bash
bd ready              # Find available work
bd show <id>          # View issue details
bd update <id> --claim  # Claim work
bd close <id>         # Complete work
```

### Rules

- Use `bd` for ALL task tracking — do NOT use TodoWrite, TaskCreate, or markdown TODO lists
- Run `bd prime` for detailed command reference and session close protocol
- Use `bd remember` for persistent knowledge — do NOT use MEMORY.md files

**Architecture in one line:** issues live in a local Dolt DB; sync uses `refs/dolt/data` on your git remote; `.beads/issues.jsonl` is a passive export. See https://github.com/gastownhall/beads/blob/main/docs/SYNC_CONCEPTS.md for details and anti-patterns.

## Session Completion

**When ending a work session**, you MUST complete ALL steps below. Work is NOT complete until `git push` succeeds.

**MANDATORY WORKFLOW:**

1. **File issues for remaining work** - Create issues for anything that needs follow-up
2. **Run quality gates** (if code changed) - Tests, linters, builds
3. **Update issue status** - Close finished work, update in-progress items
4. **PUSH TO REMOTE** - This is MANDATORY:
   ```bash
   git pull --rebase
   git push
   git status  # MUST show "up to date with origin"
   ```
5. **Clean up** - Clear stashes, prune remote branches
6. **Verify** - All changes committed AND pushed
7. **Hand off** - Provide context for next session

**CRITICAL RULES:**
- Work is NOT complete until `git push` succeeds
- NEVER stop before pushing - that leaves work stranded locally
- NEVER say "ready to push when you are" - YOU must push
- If push fails, resolve and retry until it succeeds
<!-- END BEADS INTEGRATION -->

<!-- BEGIN CODEBASE-MEMORY-MCP INTEGRATION -->
CRITICAL - Code Discovery Protocol:
1. ALWAYS use codebase-memory-mcp tools FIRST for source code exploration (`.cpp`, `.mm`, `.swift`, `.rs`, `.ts`, `.py`, etc.):
   - search_graph(name_pattern/label/qn_pattern) to find functions/classes/routes
   - trace_path(function_name, mode=calls|data_flow|cross_service) for call chains
   - get_code_snippet(qualified_name) to read source (NOT Read/cat)
   - query_graph(query) for complex Cypher patterns
   - get_architecture(aspects) for project structure
   - search_code(pattern) for text search (graph-augmented grep)
2. Use `read_file` DIRECTLY (no graph lookup needed) for:
   - Build/config files: `CMakeLists.txt`, `*.toml`, `*.json`, `*.yaml`, `*.cmake`, `*.pbxproj`, `*.xcworkspacedata`, `*.modulemap`
   - Header files read for their content (not symbol lookup): `*.h`, `*.hpp`
   - System-generated tool output files (paths under `/Users/*/Library/Application Support/Code/`)
   - Any file explicitly referenced by path in user's message
3. Use `grep_search` with `includeIgnoredFiles: true` when searching inside gitignored directories (e.g., `build/`).
4. If a project is not indexed yet, run index_repository FIRST.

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
5. Use `read_file` when you need exact raw content to edit a specific line, OR for any file type listed in rule 2 of the Code Discovery Protocol above.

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

<!-- END CODEBASE-MEMORY-MCP INTEGRATION -->
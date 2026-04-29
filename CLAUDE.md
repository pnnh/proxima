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


## gstack

Use `/browse` from gstack for **all web browsing**. Never use `mcp__claude-in-chrome__*` tools.

Available skills: `/office-hours`, `/plan-ceo-review`, `/plan-eng-review`, `/plan-design-review`, `/design-consultation`, `/design-shotgun`, `/design-html`, `/review`, `/ship`, `/land-and-deploy`, `/canary`, `/benchmark`, `/browse`, `/connect-chrome`, `/qa`, `/qa-only`, `/design-review`, `/setup-browser-cookies`, `/setup-deploy`, `/setup-gbrain`, `/retro`, `/investigate`, `/document-release`, `/codex`, `/cso`, `/autoplan`, `/plan-devex-review`, `/devex-review`, `/careful`, `/freeze`, `/guard`, `/unfreeze`, `/gstack-upgrade`, `/learn`


<!-- BEGIN BEADS INTEGRATION v:1 profile:minimal hash:ca08a54f -->
## Beads Issue Tracker

This project uses **bd (beads)** for issue tracking. Run `bd prime` to see full workflow context and commands.

## Current Beads Mode
- Mode: Embedded (single writer)
- Version: 1.0.3
- Always run `bd prime` at session start for latest context.
- Session end MUST include: git commit + git push (work is not done until pushed)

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

## Session Completion

**When ending a work session**, you MUST complete ALL steps below. Work is NOT complete until `git push` succeeds.

**MANDATORY WORKFLOW:**

1. **File issues for remaining work** - Create issues for anything that needs follow-up
2. **Run quality gates** (if code changed) - Tests, linters, builds
3. **Update issue status** - Close finished work, update in-progress items
4. **PUSH TO REMOTE** - This is MANDATORY:
   ```bash
   git pull --rebase
   bd dolt push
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
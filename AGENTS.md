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

### 5. Task tracking

All task tracking and session management **MUST** follow:

→ **./.agents/BEADS_GUIDELINES.md**

- Read it + run `bd prime` at the start of every session.
- Use `bd` for ALL tracking (no markdown TODOs).
- Strictly follow its Session Completion protocol (including mandatory `git push`).

## 6. Codebase Intelligence & Memory

All codebase exploration, semantic search, and persistent memory **MUST** follow:

→ **./.agents/CODEBASE_MEMORY_GUIDELINES.md**

- At the start of every session, read the guidelines in full and ensure both **IDE native semantic indexing** and **codebase-memory-mcp** are active.
- Prefer MCP tools from `codebase-memory-mcp` (knowledge graph queries) over raw grep/read for structural understanding.
- Use IDE built-in semantic/workspace indexing for natural language codebase search.
- Strictly follow the memory management and query protocols in the guidelines file.
- In VS Code / Cursor, also leverage native semantic indexing features for quick discovery.

All rules apply universally across tools.

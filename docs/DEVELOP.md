GitHub Copilot 说明

 /fleet 
目标：从 bd ready 提取任务，并行执行，安全处理 commit/push/close。
规则：
- 先 `bd ready --json` + `bd dep_tree`。
- 按依赖分波：无依赖任务并行（每个用独立 worktree/branch 或严格文件边界）。
- 每个 sub-agent：
  1. claim 任务。
  2. 只修改分配文件。
  3. 变更写到临时目录或本地 commit（不 push）。
  4. 完成后报告 orchestrator（包含变更摘要）。
- Orchestrator：
  1. 收集所有完成报告。
  2. 按顺序 pull + merge（解决冲突，使用 Copilot fix-merge 如果需要）。
  3. push 到 remote。
  4. 批量 `bd close` + `bd dolt push`。
- 任何冲突立即暂停并报告我手动/自动修复。
完成后运行测试 + lint。
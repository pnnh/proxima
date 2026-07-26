<!--
Sync Impact Report
- Version change: (placeholder template) → 1.0.0
- Modified principles: 全部由模板占位符替换为正式原则
  - [PRINCIPLE_1_NAME] → I. 简体中文优先（文档与沟通）
  - [PRINCIPLE_2_NAME] → II. 源码为真相
  - [PRINCIPLE_3_NAME] → III. 简洁优先
  - [PRINCIPLE_4_NAME] → IV. 精准手术式修改
  - [PRINCIPLE_5_NAME] → V. 目标驱动与可验证交付
- Added sections: 文档与语言规范；开发工作流与质量门禁；Governance 实质内容
- Removed sections: 无（原为未填充模板）
- Templates:
  - .specify/templates/plan-template.md → ✅ 已更新 Constitution Check 指引
  - .specify/templates/spec-template.md → ✅ 已更新语言说明
  - .specify/templates/tasks-template.md → ✅ 已更新语言说明
  - .specify/templates/checklist-template.md → ✅ 已更新语言说明
  - .specify/templates/constitution-template.md → ⚠ 保持上游模板形态，未改（runtime 以 memory/constitution.md 为准）
- Follow-up TODOs: 既有 specs/** 英文产物可按需逐步迁移为简体中文；不强制一次性改写历史文档
-->

# 希波万象（Proxima）项目宪章

## Core Principles

### I. 简体中文优先（文档与沟通）

所有 Spec Kit 及相关过程产物 **MUST** 使用**简体中文**撰写，包括但不限于：

- 规格：`spec.md`
- 计划与研究：`plan.md`、`research.md`、`data-model.md`、`quickstart.md`、`contracts/**`
- 任务：`tasks.md`
- 检查清单：`checklists/**`
- 缺陷流程：`assessment.md`、`fix.md`、`test.md` 等
- 其他向干系人交付的说明性报告

**技术术语**（API 名称、类型/类名、函数名、文件路径、包/库名、命令、协议名、错误码等）**MAY** 保留英文，且 **SHOULD** 在首次出现时用中文简要说明用途（若对读者不显而易见）。

说明性文字、用户故事、验收场景、功能需求表述、任务描述、成功标准、风险评估与建议 **MUST** 使用简体中文。

面向用户的代理回复 **MUST** 使用简体中文（与本宪章及 `AGENTS.md` 一致）。

**理由**：统一语言降低协作成本，避免中英混排说明导致验收歧义；标识符保留英文以保证与代码、工具链一致。

### II. 源码为真相

实现以仓库中的**源代码**为最终依据。文档与代码冲突时，代理与贡献者 **MUST**：

1. 标明差异位置（文件与行号或符号）；
2. 以代码行为为准完成任务；
3. 建议更新文档；**除非**用户明确要求修改文档，否则 **MUST NOT** 擅自扩大文档改动范围。

**理由**：跨平台多技术栈仓库中，过时文档不可避免；以源码为准可防止错误实现。

### III. 简洁优先

在满足需求的前提下，**MUST** 采用最少必要的代码与抽象。禁止为“将来可能”引入未请求的功能、分层或依赖（YAGNI）。若可用更短路径实现同等可验证结果，**SHOULD** 选择更短路径。

**理由**：降低维护成本与回归面，符合跨平台仓库的认知负担控制。

### IV. 精准手术式修改

变更 **MUST** 仅触及完成请求所必需的代码与文件。**MUST NOT** 顺带重构、重排格式或修改无关注释，除非用户明确扩大范围。每一行改动 **MUST** 能追溯到用户请求或已批准的规格/任务。

**理由**：保持 diff 可审阅、可回滚，减少意外回归。

### V. 目标驱动与可验证交付

功能与修复 **MUST** 拆解为可验证步骤，并具备明确成功标准（可观察的用户结果或可执行的检查）。多步骤工作 **SHOULD** 先给出简要计划与验证点；在工具允许时 **SHOULD** 在交付前运行构建/测试/静态检查中与改动相关的部分。

**理由**：使“完成”可判定，避免仅完成代码写入而未验证。

## 文档与语言规范

### 适用范围

- Spec Kit 目录：`specs/**`、`.specify/bugs/**`、`.specify/memory/**` 中由代理生成的叙述性内容。
- 用户可见的代理对话输出。

### 语言规则（可测试）

| 内容类型 | 语言要求 |
|----------|----------|
| 用户故事、验收标准、需求条目、任务描述、检查清单条目、报告叙述 | **MUST** 简体中文 |
| 标识符、路径、命令、第三方名称 | **MAY** 英文 |
| 代码本身 | 遵循各平台既有风格；注释 **SHOULD** 优先中文或中英双语 |
| 历史英文产物 | **MAY** 保留；新修订 **SHOULD** 改为简体中文 |

### 违规判定

若新建或本次会话修改的 `spec.md` / `plan.md` / `tasks.md` / 检查清单 / 缺陷报告主体说明为英文，且无中文叙述，则视为违反原则 I，**MUST** 在合并前改正。

## 开发工作流与质量门禁

1. **上下文**：开始任务前 **MUST** 阅读根 `README.md`、相关子项目 README，以及当前特性的 `spec.md` / `plan.md` / `tasks.md`（若存在）。
2. **宪章门禁**：`/speckit-plan` 的 Constitution Check **MUST** 核对原则 I–V；尤其确认计划与后续任务描述使用简体中文。
3. **实现**：遵循原则 III、IV；缺陷修复遵循既有 assess → fix → test 流程且报告为中文。
4. **验证**：构建或测试失败时 **MUST NOT** 声称功能已完成。

跨平台说明：各平台可选用主流技术栈（见根 README），但过程产物语言规范不因平台而豁免。

## Governance

1. 本宪章在 Spec Kit 与 AI 代理协作流程中**优先于**与之冲突的临时习惯；与 `AGENTS.md` 冲突时，以更严格且可测试的条款为准，并 **SHOULD** 同步修订二者。
2. **修订程序**：修改原则或门禁时 **MUST** 更新本文件、递增版本号、填写 **Last Amended** 日期，并在文首 Sync Impact Report 记录影响面。
3. **版本策略**（语义化）：
   - **MAJOR**：删除或重新定义既有原则，导致既有流程不兼容；
   - **MINOR**：新增原则或实质性扩展约束；
   - **PATCH**：措辞澄清、笔误、无语义变化的整理。
4. **合规审查**：PR 与代理交付物审查 **SHOULD** 抽查 Spec 产物语言与手术式 diff；复杂度增加 **MUST** 有需求或规格依据。
5. 运行时开发指引：日常编码约束见根目录 `AGENTS.md` / `Agents.md`；特性执行以 `specs/<feature>/` 为准。

**Version**: 1.0.0 | **Ratified**: 2026-07-26 | **Last Amended**: 2026-07-26

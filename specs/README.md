Github Spec Kit使用指引

创建或更新项目章程（Constitution，如果需要）
使用：text/speckit.constitution
更新项目原则：新功能必须兼容现有认证系统、复用 UI 组件库、不引入新外部依赖（除非必要），并保持向后兼容性。
这确保新功能继承整个项目的规则。

### 创建新功能的规范（Specify）
为新需求创建一个独立的规范文件（推荐编号，如 specs/005-new-feature.md）。
命令示例：text/speckit.specify
在现有用户管理系统中添加“密码重置”功能。用户通过邮箱接收一次性链接，重置后强制重新登录。必须兼容当前认证流程，不影响现有登录/注册。考虑 edge cases：链接过期、错误邮箱等。
关键：明确描述与现有系统的交互（依赖、约束、集成点）。AI 会参考现有代码库上下文。

### 澄清需求（Clarify，可选但强烈推荐）text/speckit.clarify
针对当前规范，澄清任何模糊点，特别是与现有代码的集成。
这能发现遗漏的 edge cases 或现有实现中的冲突。

### 生成技术实施计划（Plan）text/speckit.plan
必须严格遵循现有架构（例如 React + Node.js + 当前数据库 schema），复用现有工具函数和组件。优先最小变更。
强调架构一致性和复用，让新代码感觉像是原生扩展。

### 质量检查（Checklist + Analyze，可选但生产环境推荐）text/speckit.checklist
/speckit.analyze
检查规范、计划与现有代码的一致性、覆盖度和潜在冲突。

### 拆分任务（Tasks）text/speckit.tasks
生成小粒度、可独立验证的任务列表。任务常包含“搜索现有类似功能并复用”。

### 执行实现（Implement）text/speckit.implement
代理会逐任务实现，生成变更（diff）。审查每个变更，确保不破坏现有功能。

### 收敛与验证（Converge）text/speckit.converge
检查是否所有任务完成，生成剩余工作。重复 implement/converge 直到收敛。
运行测试、手动验证，并提交 PR（可结合 /speckit.taskstoissues 生成 GitHub Issues）。


### 更新/变更现有规范的处理

小调整：直接用 /speckit.specify 或 /speckit.plan + “Update the existing spec/plan for feature XXX with following changes...” 描述变更。
重大变更：创建“supersedes” 新规范，例如：text/speckit.specify
This specification supersedes 003-old-feature. 新变更描述...
然后重新生成 plan/tasks 并 implement。

### 最佳实践与注意事项（现有项目特有）

上下文工程：在聊天中引用关键现有文件（如核心模块、schema），帮助 AI 理解 codebase。
增量与隔离：大功能拆成多个小 spec；使用分支开发。
复用与兼容：Plan 阶段明确“搜索并复用现有 X”、“保持 API 向后兼容”。
测试与验证：规范中加入 acceptance criteria，任务中包含测试。
版本控制：所有 specs/plans/tasks 进入 Git，便于 review 和回溯。
性能考虑：现有项目上下文大时，Claude Code 等长上下文模型优势明显；必要时分模块处理。
迭代循环：实现后若发现问题 → 更新 spec → re-plan → re-implement（这是 SDD 的强大之处）。

示例场景：在现有博客项目中添加“阅读列表”功能 —— 从 specify（描述需求 + 与现有文章系统的交互）开始，plan 时强调复用现有数据库和 UI 组件，整个过程可快速完成且质量高。
这个流程能让新需求自然融入现有系统，而非堆积技术债。如果你提供具体项目类型（如 Web 前端、后端 API）或新需求描述，我可以给出更针对性的 prompt 示例。需要的话，也可以参考官方 Evolving Specs 指南。
# 规范质量检查清单：独立取词翻译窗口（MTTranslate）

**Purpose**: 在进入 `/speckit-plan` 技术设计前，验证 `025-translate-popup-window/spec.md` 的完整性、无歧义性与范围边界。  
**Created**: 2026-12-17  
**Feature**: [spec.md](file:///Users/Larry/Projects/PROXIMA/proxima/specs/025-translate-popup-window/spec.md)

## 内容质量

- [x] 不包含具体实现细节（未绑定特定 Qt 类实现细节或底层网络库选型，聚焦能力与契约）
- [x] 聚焦用户价值与独立取词窗口业务场景
- [x] 面向内部研发团队（需求、架构、实现、验收）且全程使用简体中文编写
- [x] 所有必填章节（User Scenarios & Testing、Requirements、Success Criteria）均已完成

## 需求完整性

- [x] 无未决的 `[NEEDS CLARIFICATION]` 标记
- [x] 所有功能需求（FR-001 ~ FR-009）均具体、可测试、可验证
- [x] 成功标准（SC-001 ~ SC-005）可量化且与具体实现代码解耦
- [x] 验收场景覆盖了独立查词、三种定位模式、跨进程控制与双语同步主流程
- [x] 边界情况已识别（Wayland 坐标限制、高频请求防乱序、屏幕边缘裁剪、单例冲突、服务离线）
- [x] 范围边界清晰（明确通过 Out of Scope 排除特性 3 悬停取词、OCR、`.mdd`、大模型整句翻译）
- [x] 依赖与假设（`services/translator`、`MTI18n`、跨平台坐标能力）已明确记录

## 就绪度检查

- [x] 所有功能需求均映射至具体用户故事与验收场景
- [x] 用户故事按 P1/P2/P3 优先级排列且每个故事均可独立测试
- [x] 关键实体（WindowMode、AnchorGeometry、LookupDisplayState、ControlCommand）定义清晰
- [x] 规范中未出现过度设计或擅自扩展未请求的功能
- [x] 已准备好交由 `/speckit-plan` 进行架构设计与实现规划

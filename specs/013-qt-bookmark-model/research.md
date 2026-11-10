# Research: Qt 书签模型

**日期**: 2026-11-10

## 1. 存储：新表 vs 改 locations

**Decision**: 新建 `bookmarks(uid, url, kind, created_at)`；启动时 `DROP TABLE IF EXISTS locations`（或忽略旧表）并 `CREATE TABLE IF NOT EXISTS bookmarks`。推荐清空，不迁移。

**Rationale**: FR-008 / 伞形 §7.4；旧 schema 无 url/kind。

**Alternatives considered**: ALTER 扩列迁移 — 可行但非推荐路径。

## 2. 服务落点

**Decision**: 新增 `BookmarkService` + `BookmarkViewModel`（QML_ELEMENT），侧栏改绑；`LocationViewModel.appendDirectory` 可保留但 UI 不再调用。不强制删除 LocationService 文件（最小改动）；侧栏数据源必须是书签。

**Rationale**: 原则 V；避免大爆炸重命名全局引用。

## 3. 规范 URL 键

**Decision**:

| 类型 | 存储 `url` |
|------|------------|
| 本地目录/文件 | 绝对本地路径（`QFileInfo::absoluteFilePath`），比较前 `QDir::cleanPath` |
| 网页 | `QUrl::toString()` 规范化后的 http(s) |

收藏前用与 `NavigationSession` 一致的当前 `currentPath`；网页即为 URL 字符串。

**Rationale**: 避免 file:// 与裸路径双条；012 地址栏已多用本地绝对路径。

## 4. kind 判定

**Decision**: 收藏时：若 `contentKind==web` → `web`；否则若 `localMode==directory` → `directory`；否则 → `file`（含 text/image/fileInfo）。

## 5. 星标 UI

**Decision**: 地址栏右侧按钮；已收藏用实心/填色，未收藏描边或空心（可用现有 `star.svg` + 透明度/色差）。点击调用 ViewModel `toggle(url, kind)`。

## 6. 侧栏打开

**Decision**: 点击 → `activeSession.submitAddress(model.url)`；与 012 管道一致。

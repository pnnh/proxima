# Contract: 应用级主侧栏布局

## 几何

1. `sidebarVisible === true` → 主侧栏宽 = `sidebarWidth`，高 = FilesPage 高，左/顶/底贴齐页面。
2. 展开控件相对 FilesPage 的 `(x,y)` 在显隐切换前后不变。
3. 主 chrome（tabBar / topToolbar / commandBar / errorBar / content Loader）左缘 = 主侧栏右缘（收起时 = 页面左缘，标签行避让展开控件）。

## 行为

1. 点击展开控件切换 `sidebarVisible`。
2. 内容模式变化不自动改 `sidebarVisible`（既有「加收藏展开」除外）。
3. 收藏交互契约保持 013–015。

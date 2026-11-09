# Contract: 地址栏与网页/文件路由

扩展 [`../009-qt-shell-navigation/contracts/local-path-navigation-contract.md`](../009-qt-shell-navigation/contracts/local-path-navigation-contract.md)。

## submitAddress(raw)

在 009 步骤之前插入：

0. `trimmed` 以 `http://` 或 `https://` 开头（大小写不敏感）：
   - 若 `!webBrowsingEnabled` → `Reject("当前构建未启用网页浏览")`
   - 若 URL 无法被接受为有效 http(s) → `Reject`
   - 否则 → `NavigateWeb(url)`（记入历史，contentKind=web）

1–7. 其余本地路径规则同 009；成功时 contentKind=file。

其它 scheme（如 `ftp://`）→ `Reject("不支持的地址格式")`。

## 历史项

| kind | uri |
|---|---|
| file | 规范化本地目录路径 |
| web | 完整 http(s) URL |

后退/前进恢复 kind+uri；UI 按 kind 显示 FilesDetail 或 WebPane。

## 页内导航

Web 视图报告 `url` 变化且与当前 web uri 不同、且由用户/页面导航引起 → 等价于 `NavigateWeb(url)`（截断前进分支）。

## 侧栏

`resetTo(path)` → 始终 file 模式。

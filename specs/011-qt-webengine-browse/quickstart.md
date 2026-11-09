# Quickstart: 011 嵌入式网页浏览

## 启用 WebEngine 构建

```bash
cmake --preset linux -DPROXIMA_ENABLE_WEBENGINE=ON
cmake --build --preset linux
```

若未安装 Qt WebEngine，配置阶段应告警并降级 OFF。

## 关闭 WebEngine 构建

```bash
cmake --preset linux -DPROXIMA_ENABLE_WEBENGINE=OFF
cmake --build --preset linux
```

**预期**：编译成功；本地文件壳可用；地址栏提交 `https://example.com` 提示不可用。

## 场景 1：打开网页（US1）

1. 启用构建启动应用，进入文件壳。
2. 地址栏输入 `https://example.com`，回车。
3. **预期**：内容区为网页；地址栏为该 URL（网络正常时 5 秒内可见内容）。

## 场景 2：文件↔网页历史（US2）

1. 打开本地目录 A，再打开 `https://example.com`。
2. 后退 → **预期**回到 A。
3. 前进 → **预期**回到网页。
4. 刷新 → **预期**网页重载，URL 不变。

## 场景 3：多标签（US3）

1. 标签 A 打开网页，标签 B 打开本地目录。
2. 切换 A/B → **预期**状态不串台。

## 场景 4：侧栏（FR-008）

1. 活动标签在网页模式时，点击侧栏某位置。
2. **预期**：回到文件列表该位置根；历史可后退回网页。

## 场景 5：降级（US4）

1. OFF 构建启动，提交 https。
2. **预期**：提示不可用，仍停留本地。

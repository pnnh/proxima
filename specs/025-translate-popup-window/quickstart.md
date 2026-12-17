# 快速验证指南：`MTTranslate`（025）

**Feature**: `025-translate-popup-window` | **Contracts**: [mttranslate-control-contract.md](./contracts/mttranslate-control-contract.md) | **Data Model**: [data-model.md](./data-model.md)

## 1. 构建目标（macOS 示例）

```bash
cmake --preset macos
cmake --build build/macos --config Debug --target MTTranslate mttranslate_tests translator_server
```

## 2. 运行无头单元测试

```bash
ctest --test-dir build/macos -R mttranslate -V --build-config Debug
```

**预期**：`WindowPlacement`（置顶/跟随鼠标/左右等高吸附/边缘裁剪）、`ControlServer`、`TranslatorClient`（含防乱序与服务离线）及 Wayland 降级测试全部通过。

## 3. 启动本地服务与 `MTTranslate` 联调

1. **启动词典与翻译后端服务（024）**：
   ```bash
   ./build/macos/services/translator/Debug/translator_server --port 18900 --dict <本地词典.sqlite或.mdx>
   ```
2. **启动独立取词翻译窗口 `MTTranslate`**：
   ```bash
   ./build/macos/tools/translator/Debug/MTTranslate.app/Contents/MacOS/MTTranslate \
     --service-url http://127.0.0.1:18900 \
     --control-port 18901
   ```
3. **验证独立查词（SC-001, SC-002）**：
   - 确认窗口呈竖向默认比例（高大于宽，默认 `320×440`），在顶部输入框输入英文或中文词汇并回车，300ms 内展示匹配词条、音标、词典来源与释义。
4. **验证外部控制接口与定位模式（SC-003）**：
   ```bash
   # 1. 健康检查
   curl -s http://127.0.0.1:18901/health

   # 2. 切换为跟随鼠标并推送查词与坐标
   curl -s -X POST http://127.0.0.1:18901/v1/mode \
     -H "Content-Type: application/json" -d '{"mode":"follow_mouse"}'
   curl -s -X POST http://127.0.0.1:18901/v1/lookup \
     -H "Content-Type: application/json" -d '{"word":"apple","cursorX":500,"cursorY":300,"show":true}'

   # 3. 切换为右侧等高吸附并推送模拟主窗口几何
   curl -s -X POST http://127.0.0.1:18901/v1/mode \
     -H "Content-Type: application/json" -d '{"mode":"dock_right"}'
   curl -s -X POST http://127.0.0.1:18901/v1/anchor \
     -H "Content-Type: application/json" -d '{"x":100,"y":80,"width":900,"height":680}'

   # 4. 隐藏与重新显示
   curl -s -X POST http://127.0.0.1:18901/v1/hide -d '{}'
   curl -s -X POST http://127.0.0.1:18901/v1/show -d '{}'
   ```
5. **验证服务离线与双语同步（SC-004, SC-005）**：
   - 停止 `translator_server` 后再次查询，确认 `MTTranslate` 显示清晰的服务未连接提示且不崩溃；
   - 在 `MTProxima` 设置页切换简体中文 / English，确认 `MTTranslate` 界面文案同步切换。

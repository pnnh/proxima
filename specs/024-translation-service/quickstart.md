# 端到端验证指南（Phase 1）：本地翻译与词典服务（services/translator）

**Feature**: `024-translation-service` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

---

## 1. 构建服务与单元测试

```bash
cmake --preset macos
cmake --build /Users/Larry/Projects/PROXIMA/proxima/build/macos --config Debug --target translator_server translator_tests
```

运行自动化单元测试（覆盖 SQLite 词典、最小 `.mdx` 样本与 `@LINK=` 防循环、HTML 清洗、中英文上下文光标取词、HTTP 接口端到端）：

```bash
ctest --test-dir /Users/Larry/Projects/PROXIMA/proxima/build/macos -R translator -V --build-config Debug
```

---

## 2. 使用 `curl` 手工启动与联调

### 2.1 生成测试用 SQLite 词典并启动服务

```bash
python3 -c '
import sqlite3
conn = sqlite3.connect("/tmp/test_ecdict.sqlite")
conn.execute("CREATE TABLE stardict(word TEXT PRIMARY KEY, phonetic TEXT, definition TEXT, translation TEXT, pos TEXT)")
conn.executemany("INSERT INTO stardict VALUES (?, ?, ?, ?, ?)", [
    ("explorer", "ɪkˈsplɔːrə(r)", "one who explores", "n. 探险家；资源管理器", "n"),
    ("资源管理器", "", "", "file explorer", "n"),
    ("管理", "", "", "manage; management", "v/n"),
])
conn.commit()
'

/Users/Larry/Projects/PROXIMA/proxima/build/macos/services/translator/Debug/translator_server \
  --port 18900 --dict /tmp/test_ecdict.sqlite
```

### 2.2 验证 HTTP 端点

```bash
# 1. 健康检查
curl -s http://127.0.0.1:18900/health

# 2. 词典列表
curl -s http://127.0.0.1:18900/v1/dictionaries

# 3. 英文大小写不敏感查词
curl -s -X POST http://127.0.0.1:18900/v1/lookup \
  -H 'Content-Type: application/json' \
  -d '{"word":"Explorer"}'

# 4. 中文上下文光标最大匹配（cursorOffset=2 落在“资源管理器”内部）
curl -s -X POST http://127.0.0.1:18900/v1/lookup \
  -H 'Content-Type: application/json' \
  -d '{"text":"跨平台资源管理器项目","cursorOffset":4}'

# 5. 整句翻译预留接口
curl -s -X POST http://127.0.0.1:18900/v1/translate \
  -H 'Content-Type: application/json' \
  -d '{"text":"Hello world","from":"en","to":"zh"}'

# 6. 非法输入（400）
curl -i -s -X POST http://127.0.0.1:18900/v1/lookup \
  -H 'Content-Type: application/json' \
  -d '{"text":"abc","cursorOffset":99}'
```

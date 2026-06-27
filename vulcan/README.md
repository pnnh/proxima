# vulcan

跨平台图片格式转换 gRPC 服务（Windows / macOS / Linux）。

为 CsWinRTApp 提供 WebP → PNG 和 SVG → PNG 两个转换接口，结果写入调用方指定的目标路径。

## 构建

依赖通过 vcpkg 管理：

```
libwebp   — WebP 解码
libpng    — PNG 编码
lunasvg   — SVG 渲染
grpc      — gRPC 框架
protobuf  — 协议序列化
spdlog    — 日志
```

```bash
cmake --build build --target vulcan_server
```

## 运行

| 环境变量 | 默认值 | 说明 |
|----------|--------|------|
| `VULCAN_HOST` | `127.0.0.1` | 监听地址 |
| `VULCAN_PORT` | `50052` | 监听端口 |

```bash
VULCAN_PORT=50052 ./vulcan_server
```

## API

两个 unary RPC，均接受源文件绝对路径和目标文件绝对路径：

```proto
rpc ConvertWebP(ConvertRequest) returns (ConvertResponse);
rpc ConvertSvg (ConvertRequest) returns (ConvertResponse);
```

`ConvertResponse.success = false` 时 `message` 携带错误描述。

SVG 固定渲染为 256×256 像素。

## 与 CsWinRTApp 集成

CsWinRTApp 通过 `VulcanGrpcClient.Shared` 连接本服务，在 `App.xaml.cs` 启动时调用：

```csharp
await VulcanGrpcClient.Shared.ConnectAsync();
```

批量转换由 `FileService.LoadFilesAsync` 在后台调度，缓存目录为  
`%TEMP%\CsWinRTApp\ConvertedToPng\`。

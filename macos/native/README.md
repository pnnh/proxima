## 运行环境说明

当前目录为希波万象文件资源管理器，macOS平台相关C++代码
 
## 生成native库

```bash
# 配置cmake
cmake --preset macos
# 生成native库
cmake --build --preset macos #--config Release
# 安装native库到指定目录
cmake --install build/macos --config Debug
```

### 创建xcframework

```bash
xcodebuild -create-xcframework -framework quantum/Frameworks/MTQuantum.framework -output quantum/Frameworks/MTQuantum.xcframework
```
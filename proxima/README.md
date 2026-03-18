## 运行环境说明

当前目录为希波万象文件资源管理器，Linux平台相关C++代码。目前只在Ubuntu 24.04 LTS x86_64上开发测试，其它平台未测试，不确定能否正常运行。

## 关于特殊库的依赖

Qt、Boost、crypto++库是通过系统包管理工具安装，其它通过vcpkg管理。参考vcpkg.json。

## 生成native库

```bash
# 配置cmake
cmake --preset linux
# 生成native库
cmake --build --preset linux #--config Release
# 安装native库到指定目录
cmake --install build/linux --config Debug
```

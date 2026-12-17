cmake_minimum_required(VERSION 3.29...4.2.3)

project(Proxima VERSION 0.1.0 LANGUAGES C CXX)

if (APPLE)
    enable_language(OBJC OBJCXX Swift)
    set(CMAKE_Swift_LANGUAGE_VERSION 6.1)
endif ()

# 设置语言标准
if (WIN32)
    set(CMAKE_C_STANDARD 23)
else ()
    set(CMAKE_C_STANDARD 23)
endif ()
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置开启显示详细的构建过程
set(CMAKE_VERBOSE_MAKEFILE ON)

# 启用测试
enable_testing()

# 添加包含和链接目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${PROJECT_BINARY_DIR})
link_directories(${PROJECT_BINARY_DIR})

if (APPLE)
    set(CMAKE_MACOSX_RPATH 1)
    link_directories(${SWIFT_LIBRARY_SEARCH_PATHS})
    set(CMAKE_Swift_FLAGS "${CMAKE_Swift_FLAGS} -cxx-interoperability-mode=default")
    set(CMAKE_XCODE_ATTRIBUTE_XCODE_VERSION "26.0")
    set(CMAKE_Swift_LANGUAGE_VERSION 6)
    set(CMAKE_Swift_FLAGS "-strict-concurrency=complete")
endif ()

# 避免警告
if (POLICY CMP0012)
    cmake_policy(SET CMP0012 NEW)
endif ()
# 针对CMake 3.30版本Boost查找相关警告
if (POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif ()

# 引用头文件导出助手函数
include(GenerateExportHeader)

# 跨平台库名称定义
set(LIB_GRAVITY_NAME "MTGravity")

#=====================macOS config========================#
if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")
    file(GLOB_RECURSE GRAVITY_SOURCES
            gravity/desktop/*.cpp
            gravity/macos/*.cpp
            gravity/macos/*.mm
            gravity/macos/module.modulemap)
endif ()
#======================windows config=============================#
if (WIN32)
    file(GLOB_RECURSE GRAVITY_SOURCES
            gravity/desktop/*.cpp
            gravity/windows/*.cpp)
endif ()

if (LINUX)
    file(GLOB_RECURSE GRAVITY_SOURCES
            gravity/desktop/*.cpp)
endif ()

#=====================跨平台共享库======================#
add_library(${LIB_GRAVITY_NAME} SHARED ${GRAVITY_SOURCES})

# 隐藏默认符号
set_target_properties(${LIB_GRAVITY_NAME} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        C_VISIBILITY_PRESET hidden
)

generate_export_header(${LIB_GRAVITY_NAME}
        BASE_NAME MTGravity           # 决定生成的宏前缀
        EXPORT_FILE_NAME          # 指定输出路径
        "${CMAKE_CURRENT_SOURCE_DIR}/gravity/export.h"
        EXPORT_MACRO_NAME MTAPI
)

# 让使用方能找到生成的头文件
target_include_directories(${LIB_GRAVITY_NAME}
        PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
        "$<INSTALL_INTERFACE:include>"
)

# 查找并引用日志库
find_package(spdlog CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE spdlog::spdlog)

# 查找并引用Boost库
find_package(Boost COMPONENTS system thread chrono filesystem url REQUIRED)
target_include_directories(${LIB_GRAVITY_NAME} PRIVATE ${Boost_INCLUDE_DIRS})
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE ${Boost_LIBRARIES})

# 查找并引用Markdown解析库
find_package(cmark CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE cmark::cmark)

# 查找并引用Sqlite解析库
find_package(unofficial-sqlite3 CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE unofficial::sqlite3::sqlite3)

# 查找并引用yaml-cpp解析库
find_package(yaml-cpp CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE yaml-cpp::yaml-cpp)

# 查找并引用lunasvg库（SVG缩略图生成）
find_package(lunasvg CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE lunasvg::lunasvg)

# 查找并引用msgpack库（WorkerManager XPC payload 序列化）
find_package(msgpack-cxx CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE msgpack-cxx)

# 查找并引用libmagic库（MIME类型检测）
find_package(unofficial-libmagic CONFIG REQUIRED)
add_library(libmagic::libmagic ALIAS unofficial::libmagic::libmagic)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE libmagic::libmagic)

# llama.cpp 推理引擎
find_package(llama CONFIG REQUIRED)
target_link_libraries(${LIB_GRAVITY_NAME} PRIVATE llama)

#=====================应用与服务======================#

# 添加跨应用共享国际化模块
add_subdirectory(common/i18n)
# 添加跨应用悬停取词协调模块
add_subdirectory(common/hover_lookup)

# 添加独立取词翻译窗口应用
add_subdirectory(tools/translator)

# 添加轻量级 PDF 阅读器模块与独立应用
add_subdirectory(tools/pdf)

# 添加proxima桌面应用，基于Qt开发，支持三大桌面平台
add_subdirectory(linux/proxima)
if (LINUX)
    add_subdirectory(backend/pulsar)
endif ()

# 添加llama.cpp集成服务
add_subdirectory(services/magnetic)
# 添加图片转换服务
add_subdirectory(services/vulcan)
# 添加本地翻译与词典服务
add_subdirectory(services/translator)
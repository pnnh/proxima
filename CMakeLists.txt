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

# 隐藏默认符号
set_target_properties(${WIN_LIB_NAME} PROPERTIES
        CXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
        C_VISIBILITY_PRESET hidden
)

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

#=====================PULSAR APP CONFIG=========================#
if (LINUX)

    #=====================PROXIMA APP CONFIG=========================#

    set(PROXIMA_APP_NAME MTProxima)

    # 查找并引用Qt库
    find_package(
            Qt6
            COMPONENTS Core
            Qml
            Quick
            Gui
            QuickControls2
            Widgets
            ShaderTools
            QuickDialogs2
            REQUIRED)

    set(CMAKE_AUTOUIC ON)
    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)

    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)

    qt_standard_project_setup()

    file(GLOB_RECURSE PROXIMA_SOURCES
            proxima/main.cpp
            proxima/services/*.cpp
            proxima/models/*.cpp
            proxima/tests/*.cpp)

    qt_add_executable(${PROXIMA_APP_NAME} MACOSX_BUNDLE WIN32 MANUAL_FINALIZATION)
    target_sources(${PROXIMA_APP_NAME} PUBLIC ${PROXIMA_SOURCES})

    target_link_libraries(
            ${PROXIMA_APP_NAME}
            PRIVATE Qt6::Core
            Qt6::Qml
            Qt6::Quick
            Qt6::Gui
            Qt6::QuickControls2
            Qt6::Widgets
            Qt6::QuickDialogs2)

    include_directories(${CMAKE_CURRENT_SOURCE_DIR}/content/sources)

    file(GLOB_RECURSE ASSETS_SOURCES
            RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
            content/*.png
            content/*.svg
            content/*.jpeg
            content/*.webp)

    file(GLOB_RECURSE MODEL_SOURCES
            RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
            content/sources/*.cpp)

    file(GLOB_RECURSE QUICK_SOURCES
            RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
            content/*.qml)

    qt_add_qml_module(
            ${PROXIMA_APP_NAME}
            URI
            quick
            VERSION
            1.0
            RESOURCES
            ${ASSETS_SOURCES}
            SOURCES
            ${MODEL_SOURCES}
            QML_FILES
            ${QUICK_SOURCES})

    qt_add_shaders(
            ${PROXIMA_APP_NAME}
            "shaders"
            BATCHABLE
            PRECOMPILE
            OPTIMIZED
            PREFIX
            "/"
            FILES
            "content/shaders/rounded.frag"
            "content/shaders/rounded.vert")

    find_package(quark CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE quark::quark)

    # 查找JSON库
    find_package(nlohmann_json CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE nlohmann_json::nlohmann_json)

    # 查找并链接模板库
    find_package(inja CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE pantor::inja)

    # 查找并引用env解析库
    find_package(libenvpp CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE libenvpp::libenvpp)

    # 查找并引用日期库
    find_package(date CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE date::date-tz)

    # 查找并引用日志库
    find_package(spdlog CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PUBLIC spdlog::spdlog)

    # 查找并引用Boost库
    set(Boost_USE_STATIC_LIBS ON)
    set(Boost_USE_MULTITHREADED ON)
    find_package(Boost COMPONENTS system thread chrono filesystem url REQUIRED)
    target_include_directories(${PROXIMA_APP_NAME} PUBLIC ${Boost_INCLUDE_DIRS})
    target_link_libraries(${PROXIMA_APP_NAME} PUBLIC ${Boost_LIBRARIES})

    # 查找并引用Markdown解析库
    find_package(cmark CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PUBLIC cmark::cmark)

    # 查找并引用Sqlite解析库
    find_package(unofficial-sqlite3 CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PUBLIC unofficial::sqlite3::sqlite3)

    # 查找并引用yaml-cpp解析库
    find_package(yaml-cpp CONFIG REQUIRED)
    target_link_libraries(${PROXIMA_APP_NAME} PUBLIC yaml-cpp::yaml-cpp)

    # 完成 Qt 目标配置
    qt_finalize_target(${PROXIMA_APP_NAME})


    set(PULSAR_APP_NAME MTPulsar)

    add_executable(${PULSAR_APP_NAME})

    file(GLOB_RECURSE APP_SOURCES pulsar/*.cpp
            quark/core/*.cpp
            quark/infra/*.cpp
            quark/services/*.cpp)

    target_sources(${PULSAR_APP_NAME} PUBLIC ${APP_SOURCES})

    find_package(quark CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE quark::quark)

    # 查找并引用Boost库
    set(Boost_NO_BOOST_CMAKE ON)
    set(Boost_USE_STATIC_LIBS ON)
    set(Boost_USE_MULTITHREADED ON)
    find_package(Boost COMPONENTS system thread chrono filesystem url REQUIRED)
    target_include_directories(${PULSAR_APP_NAME} PRIVATE ${Boost_INCLUDE_DIRS})
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE ${Boost_LIBRARIES})

    # 查找Workflow库，实现HTTP服务
    set(WORKFLOW_BUILD_STATIC_RUNTIME ON)
    find_library(workflow_lib workflow)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE ${workflow_lib})

    # 查找并引用日志库
    find_package(spdlog CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE spdlog::spdlog spdlog::spdlog_header_only)

    # 查找JSON库
    find_package(nlohmann_json CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE nlohmann_json::nlohmann_json)

    # 查找并链接模板库
    find_package(inja CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE pantor::inja)

    # 查找并引用env解析库
    find_package(libenvpp CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE libenvpp::libenvpp)

    # 查找并引用日期库
    find_package(date CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE date::date-tz)

    # 查找并引用Sqlite解析库
    find_package(unofficial-sqlite3 CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE unofficial::sqlite3::sqlite3)

    # 查找并引用yaml-cpp解析库
    find_package(yaml-cpp CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE yaml-cpp::yaml-cpp)

    # 查找并引用Markdown解析库
    find_package(cmark CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE cmark::cmark)

    # 查找并引用PostgreSQL解析库
    find_package(libpqxx CONFIG REQUIRED)
    target_link_libraries(${PULSAR_APP_NAME} PRIVATE libpqxx::pqxx)

    # 拷贝资源文件到二进制目录，方便调试
    file(COPY assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

    # 配置安装内容
    install(TARGETS ${PULSAR_APP_NAME}
            RUNTIME_DEPENDENCY_SET ${PULSAR_APP_NAME}-dependencies
            DESTINATION lib)
    install(RUNTIME_DEPENDENCY_SET ${PULSAR_APP_NAME}-dependencies)

endif ()

#=====================macOS config========================#
if (${CMAKE_SYSTEM_NAME} MATCHES "Darwin")

    set(MAC_LIB_NAME "MTKepler")

    file(GLOB_RECURSE KEPLER_SOURCES
            common/*.cpp
            macos/native/*.cpp
            macos/native/*.mm
            macos/native/module.modulemap)

    add_library(${MAC_LIB_NAME} SHARED ${KEPLER_SOURCES})

    generate_export_header(${MAC_LIB_NAME}
            BASE_NAME MTKepler           # 决定生成的宏前缀
            EXPORT_FILE_NAME          # 指定输出路径
            "${CMAKE_CURRENT_SOURCE_DIR}/common/export.h"
            EXPORT_MACRO_NAME MTAPI
    )

    # 让使用方能找到生成的头文件
    target_include_directories(${MAC_LIB_NAME}
            PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
            "$<INSTALL_INTERFACE:include>"
    )

    # 查找并引用日志库
    find_package(spdlog CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE spdlog::spdlog)

    # 查找并引用Boost库
    find_package(Boost COMPONENTS system thread chrono filesystem url REQUIRED)
    target_include_directories(${MAC_LIB_NAME} PRIVATE ${Boost_INCLUDE_DIRS})
    target_link_libraries(${MAC_LIB_NAME} PRIVATE ${Boost_LIBRARIES})

    # 查找并引用Markdown解析库
    find_package(cmark CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE cmark::cmark)

    # 查找并引用Sqlite解析库
    find_package(unofficial-sqlite3 CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE unofficial::sqlite3::sqlite3)

    # 查找并引用yaml-cpp解析库
    find_package(yaml-cpp CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE yaml-cpp::yaml-cpp)

    # 查找并引用lunasvg库（SVG缩略图生成）
    find_package(lunasvg CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE lunasvg::lunasvg)

    # 查找并引用msgpack库（WorkerManager XPC payload 序列化）
    find_package(msgpack-cxx CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE msgpack-cxx)

    # llama.cpp 推理引擎（model_loader 由 MTKepler.dylib 封装，KeplerWorker 通过 dylib 调用）
    find_package(llama CONFIG REQUIRED)
    target_link_libraries(${MAC_LIB_NAME} PRIVATE llama)

    #=====================KeplerWorker XPC Service=========================#
    set(KEPLER_WORKER_NAME "KeplerWorker")

    file(GLOB_RECURSE KEPLER_WORKER_SOURCES
            common/ipc/*.cpp
            macos/KeplerWorker/*.cpp
            macos/KeplerWorker/*.mm)

    add_executable(${KEPLER_WORKER_NAME} ${KEPLER_WORKER_SOURCES})

    target_include_directories(${KEPLER_WORKER_NAME}
            PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
    )

    # MTKepler.dylib（model_loader 现由 MTKepler 封装，xpc_handler.cpp 需链接）
    target_link_libraries(${KEPLER_WORKER_NAME} PRIVATE ${MAC_LIB_NAME})

    # 日志库
    target_link_libraries(${KEPLER_WORKER_NAME} PRIVATE spdlog::spdlog)

    install(TARGETS ${KEPLER_WORKER_NAME}
            RUNTIME DESTINATION
            "Kepler.app/Contents/XPCServices/KeplerWorker.xpc/Contents/MacOS")

endif ()
#======================windows config=============================#

if (WIN32)

    set(WIN_LIB_NAME "MTGliese")
    file(GLOB_RECURSE GLIESE_SOURCES
            common/*.cpp
            windows/gliese/*.cpp)

    add_library(${WIN_LIB_NAME} SHARED)
    target_sources(${WIN_LIB_NAME} PUBLIC ${GLIESE_SOURCES})

    generate_export_header(${WIN_LIB_NAME}
            BASE_NAME MTGliese        # 决定生成的宏前缀
            EXPORT_FILE_NAME          # 指定输出路径
            "${CMAKE_CURRENT_SOURCE_DIR}/common/export.h"
            EXPORT_MACRO_NAME MTAPI
    )

    # 让使用方能找到生成的头文件
    target_include_directories(${WIN_LIB_NAME}
            PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>"
            "$<INSTALL_INTERFACE:include>"
    )

    find_package(quark CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE quark::quark)

    # 查找并引用日志库
    find_package(spdlog CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE spdlog::spdlog)

    # 查找并引用Boost库
    find_package(Boost COMPONENTS system thread chrono filesystem url REQUIRED)
    target_include_directories(${WIN_LIB_NAME} PRIVATE ${Boost_INCLUDE_DIRS})
    target_link_libraries(${WIN_LIB_NAME} PRIVATE ${Boost_LIBRARIES})

    # 查找并引用Markdown解析库
    find_package(cmark CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE cmark::cmark)

    # 查找并引用Sqlite解析库
    find_package(unofficial-sqlite3 CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE unofficial::sqlite3::sqlite3)

    # 查找并引用yaml-cpp解析库
    find_package(yaml-cpp CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE yaml-cpp::yaml-cpp)

    find_package(lunasvg CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE lunasvg::lunasvg)

    find_package(llama CONFIG REQUIRED)
    target_link_libraries(${WIN_LIB_NAME} PRIVATE llama)

endif ()
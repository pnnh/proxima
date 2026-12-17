set(PROXIMA_APP_NAME MTProxima)

option(PROXIMA_ENABLE_WEBENGINE "Enable Qt WebEngine embedded browsing" ON)
option(PROXIMA_ENABLE_PDF "Enable Qt PDF embedded preview" ON)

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

set(PROXIMA_WEBENGINE_ENABLED OFF)
if (PROXIMA_ENABLE_WEBENGINE)
    find_package(Qt6 COMPONENTS WebEngineQuick QUIET)
    if (Qt6WebEngineQuick_FOUND)
        set(PROXIMA_WEBENGINE_ENABLED ON)
        message(STATUS "PROXIMA: Qt WebEngine browsing ENABLED")
    else ()
        message(WARNING "PROXIMA_ENABLE_WEBENGINE=ON but Qt6 WebEngineQuick not found; disabling web browsing")
    endif ()
else ()
    message(STATUS "PROXIMA: Qt WebEngine browsing DISABLED by option")
endif ()

set(PROXIMA_PDF_ENABLED OFF)
if (PROXIMA_ENABLE_PDF)
    find_package(Qt6 COMPONENTS Pdf PdfQuick QUIET)
    if (Qt6Pdf_FOUND AND Qt6PdfQuick_FOUND AND TARGET MTPdfCore)
        set(PROXIMA_PDF_ENABLED ON)
        message(STATUS "PROXIMA: Qt PDF embedded preview ENABLED")
    else ()
        message(WARNING "PROXIMA_ENABLE_PDF=ON but Qt6 Pdf/PdfQuick or MTPdfCore not found; disabling PDF preview")
    endif ()
else ()
    message(STATUS "PROXIMA: Qt PDF embedded preview DISABLED by option")
endif ()

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_standard_project_setup()

file(GLOB_RECURSE PROXIMA_SOURCES
        CONFIGURE_DEPENDS
        main.cpp
        services/*.cpp
        models/*.cpp
        tests/*.cpp)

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

include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/content/sources)

# CONFIGURE_DEPENDS：新增 qml/svg 后下次构建会重新 GLOB，避免预览页/图标未入包
file(GLOB_RECURSE ASSETS_SOURCES
        CONFIGURE_DEPENDS
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
        content/*.png
        content/*.svg
        content/*.jpeg
        content/*.webp)

file(GLOB_RECURSE MODEL_SOURCES
        CONFIGURE_DEPENDS
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
        content/sources/*.cpp)

if (APPLE)
    list(APPEND MODEL_SOURCES content/sources/open_target_picker_mac.mm)
endif ()

file(GLOB_RECURSE QUICK_SOURCES
        CONFIGURE_DEPENDS
        RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
        content/*.qml)

if (NOT PROXIMA_WEBENGINE_ENABLED)
    list(FILTER QUICK_SOURCES EXCLUDE REGEX ".*/WebPane\\.qml$")
endif ()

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

if (PROXIMA_WEBENGINE_ENABLED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE Qt6::WebEngineQuick)
    target_compile_definitions(${PROXIMA_APP_NAME} PRIVATE PROXIMA_ENABLE_WEBENGINE=1)
endif ()

if (PROXIMA_PDF_ENABLED)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE MTPdfCore MTPdfCoreplugin)
    target_compile_definitions(${PROXIMA_APP_NAME} PRIVATE
            PROXIMA_ENABLE_PDF=1
            MTPDF_BUILD_EXECUTABLE="$<TARGET_FILE:MTPdf>")
endif ()

if (APPLE)
    target_link_libraries(${PROXIMA_APP_NAME} PRIVATE "-framework AppKit")
endif ()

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
target_link_libraries(${PROXIMA_APP_NAME} PRIVATE quark::quark MTI18n MTHoverLookup)
if (TARGET MTTranslate)
    target_compile_definitions(${PROXIMA_APP_NAME} PRIVATE
            MTTRANSLATE_BUILD_EXECUTABLE="$<TARGET_FILE:MTTranslate>")
endif ()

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

find_package(
        Qt6
        COMPONENTS Core
        Gui
        Qml
        Quick
        QuickControls2
        QuickDialogs2
        Widgets
        Pdf
        PdfQuick
        REQUIRED)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_standard_project_setup()

# ── 共享核心 QML 模块（MTPdfCore）──────────────────────────────────────────────
add_library(MTPdfCore STATIC)

set_source_files_properties(
        core/qml/PdfViewer.qml
        PROPERTIES QT_RESOURCE_ALIAS PdfViewer.qml
)
set_source_files_properties(
        core/qml/PdfPreviewPane.qml
        PROPERTIES QT_RESOURCE_ALIAS PdfPreviewPane.qml
)
set_source_files_properties(
        core/qml/PdfToolBar.qml
        PROPERTIES QT_RESOURCE_ALIAS PdfToolBar.qml
)

qt_add_qml_module(
        MTPdfCore
        URI MTPdf
        VERSION 1.0
        SOURCES
        core/pdf_launcher.h
        core/pdf_launcher.cpp
        QML_FILES
        core/qml/PdfViewer.qml
        core/qml/PdfPreviewPane.qml
        core/qml/PdfToolBar.qml
)

target_include_directories(MTPdfCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(
        MTPdfCore
        PUBLIC
        MTI18n
        MTHoverLookup
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Pdf
        Qt6::PdfQuick
)

# ── 独立 PDF 阅读器应用（MTPdf）───────────────────────────────────────────────
qt_add_executable(MTPdf MACOSX_BUNDLE WIN32 MANUAL_FINALIZATION
        app/main.cpp
        app/pdf_application.h
        app/pdf_application.cpp
        app/pdf_window_manager.h
        app/pdf_window_manager.cpp
)

set_source_files_properties(
        app/qml/PdfMainWindow.qml
        PROPERTIES QT_RESOURCE_ALIAS PdfMainWindow.qml
)

qt_add_qml_module(
        MTPdf
        URI MTPdfApp
        VERSION 1.0
        QML_FILES
        app/qml/PdfMainWindow.qml
)

target_link_libraries(
        MTPdf
        PRIVATE
        MTPdfCore
        MTPdfCoreplugin
        Qt6::Widgets
        Qt6::QuickDialogs2
)

if (TARGET MTTranslate)
    target_compile_definitions(MTPdf PRIVATE
            MTTRANSLATE_BUILD_EXECUTABLE="$<TARGET_FILE:MTTranslate>")
endif ()

if (APPLE)
    set_target_properties(MTPdf PROPERTIES
            MACOSX_BUNDLE_BUNDLE_NAME "MTPdf"
            MACOSX_BUNDLE_GUI_IDENTIFIER "xyz.huable.MTPdf"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/app/macos/Info.plist.in"
    )
endif ()

qt_finalize_target(MTPdf)

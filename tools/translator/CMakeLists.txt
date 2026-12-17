find_package(
        Qt6
        COMPONENTS Core
        Gui
        Qml
        Quick
        QuickControls2
        Network
        Test
        REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

qt_policy(SET QTP0001 NEW)
qt_policy(SET QTP0004 NEW)

qt_standard_project_setup()

# ── 独立取词窗口核心库（MTTranslateCore，无头可测）────────────────────────────
add_library(MTTranslateCore STATIC
        core/types.h
        core/window_placement.h
        core/window_placement.cpp
        core/translator_client.h
        core/translator_client.cpp
        core/control_server.h
        core/control_server.cpp
        core/lookup_controller.h
        core/lookup_controller.cpp
)

target_include_directories(MTTranslateCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
target_link_libraries(MTTranslateCore
        PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Network
)

# ── 独立取词翻译窗口应用（MTTranslate）──────────────────────────────────────────
qt_add_executable(MTTranslate MACOSX_BUNDLE WIN32 MANUAL_FINALIZATION
        app/main.cpp
)

set_source_files_properties(
        app/qml/TranslatePopupWindow.qml
        PROPERTIES QT_RESOURCE_ALIAS TranslatePopupWindow.qml
)

qt_add_qml_module(
        MTTranslate
        URI MTTranslateApp
        VERSION 1.0
        QML_FILES
        app/qml/TranslatePopupWindow.qml
)

target_link_libraries(MTTranslate
        PRIVATE
        MTTranslateCore
        MTI18n
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::Network
)

if (APPLE)
    set_target_properties(MTTranslate PROPERTIES
            MACOSX_BUNDLE_BUNDLE_NAME "MTTranslate"
            MACOSX_BUNDLE_GUI_IDENTIFIER "xyz.huable.MTTranslate"
            MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/app/macos/Info.plist.in"
    )
endif ()

qt_finalize_target(MTTranslate)

# ── 无头单元测试（mttranslate_tests）───────────────────────────────────────────
add_executable(mttranslate_tests
        tests/mttranslate_tests.cpp
)

target_link_libraries(mttranslate_tests
        PRIVATE
        MTTranslateCore
        Qt6::Core
        Qt6::Network
        Qt6::Test
)

add_test(NAME mttranslate_tests COMMAND mttranslate_tests)

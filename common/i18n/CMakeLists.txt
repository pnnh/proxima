set(CMAKE_AUTOMOC ON)

find_package(Qt6 COMPONENTS Core Qml LinguistTools REQUIRED)

add_library(MTI18n STATIC
        language_manager.h
        language_manager.cpp
)

target_include_directories(MTI18n PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MTI18n PUBLIC Qt6::Core Qt6::Qml)

qt_add_lrelease(
        TS_FILES translations/proxima_en_US.ts
        QM_FILES_OUTPUT_VARIABLE MTI18N_QM_FILES
)

set_source_files_properties(
        ${MTI18N_QM_FILES}
        PROPERTIES QT_RESOURCE_ALIAS proxima_en_US.qm
)

qt_add_resources(MTI18n "mti18n_translations"
        PREFIX "/i18n"
        FILES ${MTI18N_QM_FILES}
)

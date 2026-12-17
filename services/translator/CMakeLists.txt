find_package(workflow CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)
find_package(ZLIB REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

find_library(WORKFLOW_LIBRARY
        NAMES workflow
        PATHS "${WORKFLOW_LIB_DIR}" "${WORKFLOW_LIB_DIR}/../debug/lib"
        NO_DEFAULT_PATH
        REQUIRED)

add_library(translator_core STATIC
        core/html_sanitizer.cpp
        core/word_extractor.cpp
        dict/dictionary_manager.cpp
        dict/sqlite/sqlite_dictionary.cpp
        dict/mdx/ripemd128.cpp
        dict/mdx/mdx_dictionary.cpp
        server/http_server.cpp
)

target_include_directories(translator_core PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${WORKFLOW_INCLUDE_DIR}
)

target_link_libraries(translator_core PUBLIC
        ${WORKFLOW_LIBRARY}
        nlohmann_json::nlohmann_json
        unofficial::sqlite3::sqlite3
        ZLIB::ZLIB
        spdlog::spdlog
        OpenSSL::SSL
        OpenSSL::Crypto
        Threads::Threads
)

if (WIN32)
    target_link_libraries(translator_core PUBLIC ws2_32)
endif ()

add_executable(translator_server
        server/main.cpp
)
target_link_libraries(translator_server PRIVATE translator_core)

add_executable(translator_tests
        tests/translator_tests.cpp
)
target_link_libraries(translator_tests PRIVATE translator_core)

add_test(NAME translator_tests COMMAND translator_tests)

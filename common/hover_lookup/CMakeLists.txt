set(CMAKE_AUTOMOC ON)

find_package(Qt6 COMPONENTS Core Gui Network Test REQUIRED)

add_library(MTHoverLookup STATIC
        hover_lookup_client.h
        hover_lookup_client.cpp
)

target_include_directories(MTHoverLookup PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(MTHoverLookup
        PUBLIC
        Qt6::Core
        Qt6::Gui
        Qt6::Network
)

add_executable(hover_lookup_tests
        tests/hover_lookup_tests.cpp
)

target_link_libraries(hover_lookup_tests
        PRIVATE
        MTHoverLookup
        Qt6::Core
        Qt6::Network
        Qt6::Test
)

add_test(NAME hover_lookup_tests COMMAND hover_lookup_tests)

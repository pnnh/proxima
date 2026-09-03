# ── Find packages ──────────────────────────────────────────────────────────────
find_package(gRPC     CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)
find_package(spdlog   CONFIG REQUIRED)
find_package(WebP     CONFIG REQUIRED)
find_package(PNG              REQUIRED)
find_package(lunasvg  CONFIG REQUIRED)
find_package(unofficial-sqlite3 CONFIG REQUIRED)

# ── Proto codegen ──────────────────────────────────────────────────────────────
find_program(PROTOC          protoc          REQUIRED)
find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)

set(PROTO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/protocol/vulcan.proto")
set(PROTO_OUT  "${CMAKE_CURRENT_BINARY_DIR}/proto_gen")
file(MAKE_DIRECTORY ${PROTO_OUT})

get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)

add_custom_command(
        OUTPUT
        "${PROTO_OUT}/${PROTO_NAME}.pb.cc"
        "${PROTO_OUT}/${PROTO_NAME}.pb.h"
        "${PROTO_OUT}/${PROTO_NAME}.grpc.pb.cc"
        "${PROTO_OUT}/${PROTO_NAME}.grpc.pb.h"
        COMMAND ${PROTOC}
        --cpp_out=${PROTO_OUT}
        --grpc_out=${PROTO_OUT}
        --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN}
        -I "${CMAKE_CURRENT_SOURCE_DIR}/protocol"
        ${PROTO_FILE}
        DEPENDS ${PROTO_FILE}
        COMMENT "Generating C++ proto stubs for vulcan"
)

# ── Proto stubs library ────────────────────────────────────────────────────────
add_library(vulcan_proto STATIC
        "${PROTO_OUT}/${PROTO_NAME}.pb.cc"
        "${PROTO_OUT}/${PROTO_NAME}.grpc.pb.cc"
)
target_include_directories(vulcan_proto PUBLIC ${PROTO_OUT})
target_link_libraries(vulcan_proto PUBLIC
        gRPC::grpc++
        protobuf::libprotobuf
)

# ── Converter library ──────────────────────────────────────────────────────────
add_library(vulcan_converter STATIC
        converter/webp_converter.cpp
        converter/svg_converter.cpp
)
target_include_directories(vulcan_converter PUBLIC converter)
target_link_libraries(vulcan_converter PUBLIC
        WebP::webp
        PNG::PNG
        lunasvg::lunasvg
        spdlog::spdlog
)

# ── Indexer library（目录索引 + 关键词搜索）──────────────────────────────────────
add_library(vulcan_indexer STATIC
        indexer/index_service.cpp
        indexer/search_service.cpp
)
target_include_directories(vulcan_indexer PUBLIC indexer)
target_link_libraries(vulcan_indexer PUBLIC
        vulcan_proto
        unofficial::sqlite3::sqlite3
        spdlog::spdlog
)

# ── Server executable ──────────────────────────────────────────────────────────
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/server/main.cpp")
    add_executable(vulcan_server
            server/main.cpp
            server/service_impl.cpp
    )
    target_include_directories(vulcan_server PRIVATE server)
    target_link_libraries(vulcan_server PRIVATE
            vulcan_proto
            vulcan_converter
            vulcan_indexer
            gRPC::grpc++
            spdlog::spdlog
    )
endif ()

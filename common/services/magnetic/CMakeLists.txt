# ── Find packages ──────────────────────────────────────────────────────────────
find_package(gRPC CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(llama CONFIG REQUIRED)

# ── Proto codegen ──────────────────────────────────────────────────────────────
find_program(PROTOC protoc REQUIRED)
find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)

set(PROTO_FILE "${CMAKE_CURRENT_SOURCE_DIR}/protocol/service.proto")
set(PROTO_OUT "${CMAKE_CURRENT_BINARY_DIR}/proto_gen")
set(GOOGLEAPIS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/vendor/googleapis")
file(MAKE_DIRECTORY ${PROTO_OUT})
file(MAKE_DIRECTORY "${PROTO_OUT}/google/api")

get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)

# ── Compile vendored googleapis protos (annotations + http) ───────────────────
# service.pb.h includes google/api/annotations.pb.h, so we must generate it.
add_custom_command(
        OUTPUT
        "${PROTO_OUT}/google/api/annotations.pb.cc"
        "${PROTO_OUT}/google/api/annotations.pb.h"
        "${PROTO_OUT}/google/api/http.pb.cc"
        "${PROTO_OUT}/google/api/http.pb.h"
        COMMAND ${PROTOC}
        --cpp_out=${PROTO_OUT}
        -I "${GOOGLEAPIS_DIR}"
        "${GOOGLEAPIS_DIR}/google/api/annotations.proto"
        "${GOOGLEAPIS_DIR}/google/api/http.proto"
        DEPENDS
        "${GOOGLEAPIS_DIR}/google/api/annotations.proto"
        "${GOOGLEAPIS_DIR}/google/api/http.proto"
        COMMENT "Generating C++ proto stubs from googleapis protos"
)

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
        -I "${GOOGLEAPIS_DIR}"
        ${PROTO_FILE}
        DEPENDS ${PROTO_FILE}
        COMMENT "Generating C++ proto stubs from ${PROTO_FILE}"
)

add_library(magnetic_proto STATIC
        "${PROTO_OUT}/google/api/annotations.pb.cc"
        "${PROTO_OUT}/google/api/http.pb.cc"
        "${PROTO_OUT}/${PROTO_NAME}.pb.cc"
        "${PROTO_OUT}/${PROTO_NAME}.grpc.pb.cc"
)
target_include_directories(magnetic_proto PUBLIC ${PROTO_OUT})
target_link_libraries(magnetic_proto PUBLIC
        gRPC::grpc++
        protobuf::libprotobuf
)

# ── Model loader library ───────────────────────────────────────────────────────
add_library(magnetic_model STATIC
        model_loader/model_loader.cpp
        model_loader/analysis_engine.cpp
)
target_include_directories(magnetic_model PUBLIC model_loader)
target_link_libraries(magnetic_model PUBLIC spdlog::spdlog)
# llama.cpp: prefer vcpkg target, fall back to find_package
if (TARGET llama)
    target_link_libraries(magnetic_model PUBLIC llama)
elseif (TARGET llama::llama)
    target_link_libraries(magnetic_model PUBLIC llama::llama)
endif ()

# mtmd (multimodal) library – built unconditionally by the llama-cpp overlay port
# llama-config.cmake does not export a 'mtmd' CMake target, so we find it manually.
if (NOT TARGET mtmd)
    find_library(MTMD_LIBRARY mtmd REQUIRED)
    add_library(mtmd UNKNOWN IMPORTED)
    set_target_properties(mtmd PROPERTIES
            IMPORTED_LOCATION "${MTMD_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${LLAMA_INCLUDE_DIR}"
            INTERFACE_LINK_LIBRARIES "llama")
endif ()
target_link_libraries(magnetic_model PUBLIC mtmd)

# ── Server executable ──────────────────────────────────────────────────────────
# server/ sources added in magnetic-4; guard with EXISTS so this CMakeLists.txt
# is usable before that task lands.
if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/server/main.cpp")
    add_executable(magnetic_server
            server/main.cpp
            server/service_impl.cpp
            server/auth_interceptor.cpp
    )
    target_include_directories(magnetic_server PRIVATE server)
    target_link_libraries(magnetic_server PRIVATE
            magnetic_proto
            magnetic_model
            gRPC::grpc++
            spdlog::spdlog
    )
endif ()

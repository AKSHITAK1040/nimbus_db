cmake_minimum_required(VERSION 3.20)

project(DistributedKV VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

option(DISTRIBUTEDKV_BUILD_TESTS "Build tests" ON)
option(DISTRIBUTEDKV_BUILD_BENCHMARKS "Build benchmarks" ON)

find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)

set(PROTO_FILE ${CMAKE_CURRENT_SOURCE_DIR}/proto/distributed_kv.proto)
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_DIR})

add_custom_command(
  OUTPUT
    ${GENERATED_DIR}/distributed_kv.pb.cc
    ${GENERATED_DIR}/distributed_kv.pb.h
    ${GENERATED_DIR}/distributed_kv.grpc.pb.cc
    ${GENERATED_DIR}/distributed_kv.grpc.pb.h
  COMMAND $<TARGET_FILE:protobuf::protoc>
  ARGS
    --proto_path=${CMAKE_CURRENT_SOURCE_DIR}/proto
    --cpp_out=${GENERATED_DIR}
    --grpc_out=${GENERATED_DIR}
    --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
    ${PROTO_FILE}
  DEPENDS ${PROTO_FILE}
  VERBATIM
)

add_library(distributedkv_proto STATIC
  ${GENERATED_DIR}/distributed_kv.pb.cc
  ${GENERATED_DIR}/distributed_kv.grpc.pb.cc
)

target_include_directories(distributedkv_proto
  PUBLIC
    ${GENERATED_DIR}
)

target_link_libraries(distributedkv_proto
  PUBLIC
    protobuf::libprotobuf
    gRPC::grpc++
)

add_library(distributedkv_core STATIC
  hashing/consistent_hash.cpp
  storage/storage_engine.cpp
  storage/wal.cpp
  replication/replication_manager.cpp
  recovery/recovery_manager.cpp
  coordinator/cluster_manager.cpp
  rpc/grpc_node_client.cpp
  node/grpc_node_server.cpp
)

target_include_directories(distributedkv_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(distributedkv_core
  PUBLIC
    distributedkv_proto
)

add_executable(distributedkv_node
  node/main.cpp
)

target_link_libraries(distributedkv_node
  PRIVATE
    distributedkv_core
)

add_executable(distributedkv_coordinator
  coordinator/main.cpp
)

target_link_libraries(distributedkv_coordinator
  PRIVATE
    distributedkv_core
)

if(DISTRIBUTEDKV_BUILD_TESTS)
  add_executable(distributedkv_tests
    tests/main.cpp
  )

  target_link_libraries(distributedkv_tests
    PRIVATE
      distributedkv_core
  )

  add_test(NAME distributedkv_tests COMMAND distributedkv_tests)
endif()

if(DISTRIBUTEDKV_BUILD_BENCHMARKS)
  add_executable(distributedkv_benchmark
    benchmarks/main.cpp
  )

  target_link_libraries(distributedkv_benchmark
    PRIVATE
      distributedkv_core
  )
endif()


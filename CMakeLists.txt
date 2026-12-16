cmake_minimum_required(VERSION 3.14)
project(SRS VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)

file(GLOB_RECURSE SRC_CORE      ${CMAKE_SOURCE_DIR}/core/*.cpp)
file(GLOB_RECURSE SRC_KERNEL    ${CMAKE_SOURCE_DIR}/kernel/*.cpp)
file(GLOB_RECURSE SRC_PROTOCOL  ${CMAKE_SOURCE_DIR}/protocol/*.cpp)
file(GLOB_RECURSE SRC_SERVER    ${CMAKE_SOURCE_DIR}/server/*.cpp)
set(SRS_MAIN ${CMAKE_SOURCE_DIR}/main/srs_main.cpp)

add_executable(${PROJECT_NAME}
    ${SRS_MAIN}
    ${SRC_CORE}
    ${SRC_KERNEL}
    ${SRC_PROTOCOL}
    ${SRC_SERVER}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/core
    ${CMAKE_SOURCE_DIR}/kernel
    ${CMAKE_SOURCE_DIR}/protocol
    ${CMAKE_SOURCE_DIR}/server
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/3rdparty/St_Coroutine/inc
    ${CMAKE_SOURCE_DIR}/3rdparty/llhttp/include
    ${CMAKE_SOURCE_DIR}/3rdparty/tomlplusplus/include/toml++
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/3rdparty/St_Coroutine/lib/libcoroutine.so
    ${CMAKE_SOURCE_DIR}/3rdparty/llhttp/lib/libllhttp.so
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Woverloaded-virtual
    -Wformat=2
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${OUTPUT_DIRECTORY}
    BUILD_RPATH "${CMAKE_SOURCE_DIR}/3rdparty/St_Coroutine/lib;${CMAKE_SOURCE_DIR}/3rdparty/llhttp/lib"
)

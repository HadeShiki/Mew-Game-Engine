cmake_minimum_required(VERSION 3.16)
project(Mew VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Build Rust backend as cdylib
set(RUST_BACKEND_DIR ${CMAKE_SOURCE_DIR}/backend)
set(RUST_TARGET_DIR ${RUST_BACKEND_DIR}/target)
set(RUST_LIB_NAME backend)

if(MSVC)
    set(RUST_LIB_FILE ${RUST_TARGET_DIR}/release/${RUST_LIB_NAME}.dll.lib)
    set(RUST_DLL_FILE ${RUST_TARGET_DIR}/release/${RUST_LIB_NAME}.dll)
else()
    set(RUST_LIB_FILE ${RUST_TARGET_DIR}/release/lib${RUST_LIB_NAME}.so)
    set(RUST_DLL_FILE ${RUST_TARGET_DIR}/release/lib${RUST_LIB_NAME}.so)
endif()

add_custom_command(
    OUTPUT ${RUST_LIB_FILE} ${RUST_DLL_FILE}
    COMMAND ${CMAKE_COMMAND} -E env CARGO_TARGET_DIR=${RUST_TARGET_DIR} cargo build --release --manifest-path ${RUST_BACKEND_DIR}/Cargo.toml
    DEPENDS ${RUST_BACKEND_DIR}/Cargo.toml ${RUST_BACKEND_DIR}/src/lib.rs
    WORKING_DIRECTORY ${RUST_BACKEND_DIR}
    COMMENT "Building Rust backend cdylib"
    VERBATIM
)

add_custom_target(rust_backend ALL DEPENDS ${RUST_LIB_FILE} ${RUST_DLL_FILE})

# Dear ImGui (docking now in master)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.4-docking
)
FetchContent_GetProperties(imgui)
if(NOT imgui_POPULATED)
    FetchContent_Populate(imgui)
    set(IMGUI_SRC ${imgui_SOURCE_DIR})
    set(IMGUI_BACKENDS ${imgui_SOURCE_DIR}/backends)
else()
    set(IMGUI_SRC ${imgui_SOURCE_DIR})
    set(IMGUI_BACKENDS ${imgui_SOURCE_DIR}/backends)
endif()

add_subdirectory(core)

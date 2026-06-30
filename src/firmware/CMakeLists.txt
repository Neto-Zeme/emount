cmake_minimum_required(VERSION 3.28)

# ---------------------------------------------------------------------------
# pico-sdk location — prefer env var, fall back to submodule path
# ---------------------------------------------------------------------------
if(DEFINED ENV{PICO_SDK_PATH})
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/pico-sdk/CMakeLists.txt")
    set(PICO_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../3rdparty/pico-sdk")
else()
    message(FATAL_ERROR
        "pico-sdk not found. Either:\n"
        "  export PICO_SDK_PATH=/path/to/pico-sdk\n"
        "  or: git submodule update --init 3rdparty/pico-sdk")
endif()

include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

# ---------------------------------------------------------------------------
# Project
# ---------------------------------------------------------------------------
project(emount-firmware C CXX ASM)

set(CMAKE_C_STANDARD   17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

pico_sdk_init()

# ---------------------------------------------------------------------------
# Compiler flags
# ---------------------------------------------------------------------------
add_compile_options(
    -Wall
    -Wextra
    -Werror
    -Wno-unused-parameter  # common in stub phase
)

add_subdirectory(emount-adapter)

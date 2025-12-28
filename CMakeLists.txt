# ============================================================================
# CMakeLists.txt - Strategy Design Pattern Demo
# ============================================================================
#
# This CMake configuration builds the Strategy pattern demonstration.
# It requires a C++20 compliant compiler.
#
# BUILD INSTRUCTIONS:
# -------------------
#   mkdir build && cd build
#   cmake ..
#   cmake --build .
#   ./strategy_demo
#
# Or with a specific generator:
#   cmake -G "Unix Makefiles" ..
#   make
#
# For debug build:
#   cmake -DCMAKE_BUILD_TYPE=Debug ..
#
# REQUIREMENTS:
# -------------
#   - CMake 3.20 or later
#   - C++20 compliant compiler:
#     - GCC 10+ (recommended: GCC 11+)
#     - Clang 12+ (recommended: Clang 14+)
#     - MSVC 19.29+ (Visual Studio 2019 16.10+)
#
# ============================================================================

cmake_minimum_required(VERSION 3.20)

# Project definition
project(
    StrategyPatternDemo
    VERSION 1.0.0
    DESCRIPTION "Demonstration of the Strategy Design Pattern (GoF)"
    LANGUAGES CXX
)

# ============================================================================
# C++20 Configuration
# ============================================================================

# Require C++20 standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Don't allow falling back to older standards
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Compiler Warnings and Flags
# ============================================================================

# Enable helpful warnings for development
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall           # Enable most warnings
        -Wextra         # Enable extra warnings
        -Wpedantic      # Enforce strict standard compliance
        -Wconversion    # Warn on implicit type conversions
        -Wshadow        # Warn when a variable shadows another
    )
elseif(MSVC)
    add_compile_options(
        /W4             # Warning level 4 (high)
        /permissive-    # Strict standard compliance
    )
endif()

# ============================================================================
# Source Files
# ============================================================================

# Header files (for IDE project organization)
set(HEADER_FILES
    include/payment_strategy.hpp
    include/compression_strategy.hpp
    include/sorting_strategy.hpp
    include/formatting_strategy.hpp
)

# Source files
set(SOURCE_FILES
    src/payment_strategy.cpp
    src/compression_strategy.cpp
    src/sorting_strategy.cpp
    src/formatting_strategy.cpp
)

# Main file
set(MAIN_FILE main.cpp)

# ============================================================================
# Build Targets
# ============================================================================

# Create executable
add_executable(strategy_demo
    ${MAIN_FILE}
    ${SOURCE_FILES}
    ${HEADER_FILES}
)

# Include directories
target_include_directories(strategy_demo
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ============================================================================
# Optional: Create a library for reuse
# ============================================================================

# Create a static library with the strategy implementations
# This allows the strategies to be used in other projects
add_library(strategy_lib STATIC
    ${SOURCE_FILES}
    ${HEADER_FILES}
)

target_include_directories(strategy_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ============================================================================
# Installation (Optional)
# ============================================================================

# Install the executable
install(TARGETS strategy_demo
    RUNTIME DESTINATION bin
)

# Install headers (if using as a library)
install(DIRECTORY include/
    DESTINATION include/strategy
)

# ============================================================================
# Build Information Output
# ============================================================================

message(STATUS "")
message(STATUS "═══════════════════════════════════════════════════════════════")
message(STATUS "  Strategy Pattern Demo - Build Configuration")
message(STATUS "═══════════════════════════════════════════════════════════════")
message(STATUS "  CMake Version:     ${CMAKE_VERSION}")
message(STATUS "  C++ Compiler:      ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  C++ Standard:      C++${CMAKE_CXX_STANDARD}")
message(STATUS "  Build Type:        ${CMAKE_BUILD_TYPE}")
message(STATUS "  Source Directory:  ${CMAKE_SOURCE_DIR}")
message(STATUS "  Binary Directory:  ${CMAKE_BINARY_DIR}")
message(STATUS "═══════════════════════════════════════════════════════════════")
message(STATUS "")

cmake_minimum_required(VERSION 3.20)
project(core-logger VERSION 0.9.0 LANGUAGES CXX)

# ============================================================================
# Project Description
# ============================================================================

set(PROJECT_DESCRIPTION "Core Logger - Universal C++20 Logging Library")
set(PROJECT_HOMEPAGE_URL "https://github.com/Strg-Alt-Entf-0x00/logger")

# ============================================================================
# Options
# ============================================================================

option(CORE_LOGGER_JSON_SUPPORT "Enable JSON logging (requires yyjson)" OFF)

# ============================================================================
# Interface Library (Header-Only)
# ============================================================================

add_library(core-logger INTERFACE)
add_library(core::logger ALIAS core-logger)

target_include_directories(core-logger INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(core-logger INTERFACE cxx_std_20)

# ============================================================================
# Optional: JSON Support (yyjson)
# ============================================================================

if(CORE_LOGGER_JSON_SUPPORT)
    include(FetchContent)
    set(YYJSON_BUILD_TESTS OFF CACHE BOOL "Disable yyjson tests" FORCE)
    set(YYJSON_BUILD_FUZZER OFF CACHE BOOL "Disable yyjson fuzzers" FORCE)
    set(YYJSON_BUILD_MISC OFF CACHE BOOL "Disable yyjson miscellaneous tools" FORCE)
    set(YYJSON_BUILD_DOC OFF CACHE BOOL "Disable yyjson documentation" FORCE)
    FetchContent_Declare(yyjson
        GIT_REPOSITORY https://github.com/ibireme/yyjson.git
        GIT_TAG 7871d321ff4cd8068c1f777c97975dc2fb640ab3
    )
    FetchContent_MakeAvailable(yyjson)

    if(NOT TARGET yyjson::yyjson)
        add_library(yyjson::yyjson ALIAS yyjson)
    endif()
    target_compile_definitions(core-logger INTERFACE CORE_LOGGER_JSON_SUPPORT)
    target_link_libraries(core-logger INTERFACE yyjson::yyjson)
endif()

# ============================================================================
# Installation
# ============================================================================

include(GNUInstallDirs)

# Install headers
install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.hpp"
)

# Install targets
install(TARGETS core-logger
    EXPORT core-logger-targets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install export
install(EXPORT core-logger-targets
    FILE core-logger-targets.cmake
    NAMESPACE core::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core-logger
)

# Create and install config file
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/core-logger-config.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/core-logger-config.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core-logger
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/core-logger-config-version.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/core-logger-config.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/core-logger-config-version.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core-logger
)

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "========================================")
message(STATUS "core-logger Configuration")
message(STATUS "========================================")
message(STATUS "Version:        ${PROJECT_VERSION}")
message(STATUS "Build Type:     N/A (Header-only)")
message(STATUS "C++ Standard:   C++20")
message(STATUS "JSON Support:   ${CORE_LOGGER_JSON_SUPPORT}")
message(STATUS "========================================")
message(STATUS "")

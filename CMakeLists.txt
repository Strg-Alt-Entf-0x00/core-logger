cmake_minimum_required(VERSION 3.20)
project(core-logger VERSION 0.9.0 LANGUAGES CXX)

# ============================================================================
# Project Description
# ============================================================================

set(PROJECT_DESCRIPTION "Core Logger - Universal C++20 Logging Library")
set(PROJECT_HOMEPAGE_URL "https://github.com/Strg-Alt-Entf-0x00/core-logger")

# ============================================================================
# Options
# ============================================================================

option(CORE_LOGGER_JSON_SUPPORT "Enable JSON logging (requires yyjson)" OFF)
option(CORE_LOGGER_BUILD_EXAMPLES "Build the basic example program" OFF)

# ============================================================================
# Interface Library (Header-Only)
# ============================================================================

add_library(core_logger INTERFACE)
add_library(core_logger::core_logger ALIAS core_logger)

target_include_directories(core_logger INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(core_logger INTERFACE cxx_std_20)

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
        GIT_TAG 0.13.0
    )
    FetchContent_MakeAvailable(yyjson)

    if(NOT TARGET yyjson::yyjson)
        add_library(yyjson::yyjson ALIAS yyjson)
    endif()
    target_compile_definitions(core_logger INTERFACE CORE_LOGGER_JSON_SUPPORT)
    target_link_libraries(core_logger INTERFACE yyjson::yyjson)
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
install(TARGETS core_logger
    EXPORT core-logger-targets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install export
install(EXPORT core-logger-targets
    FILE core-logger-targets.cmake
    NAMESPACE core_logger::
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

if(CORE_LOGGER_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

install(FILES
    README.md
    LICENSE
    CHANGELOG.md
    THIRD_PARTY_NOTICES.md
    DESTINATION ${CMAKE_INSTALL_DATADIR}/doc/core-logger
)

if(CORE_LOGGER_JSON_SUPPORT)
    if(NOT EXISTS "${yyjson_SOURCE_DIR}/LICENSE")
        message(FATAL_ERROR "yyjson's LICENSE file is required for JSON-enabled installations.")
    endif()
    install(FILES "${yyjson_SOURCE_DIR}/LICENSE"
        DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/core-logger/yyjson
    )
endif()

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

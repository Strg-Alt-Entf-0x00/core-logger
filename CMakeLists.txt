cmake_minimum_required(VERSION 3.20)
project(core-logger
    VERSION 0.9.0
    DESCRIPTION "C++20 header-only logging library"
    HOMEPAGE_URL "https://github.com/Strg-Alt-Entf-0x00/core-logger"
    LANGUAGES CXX
)

option(CORE_LOGGER_JSON_SUPPORT "Enable JSON logging (requires yyjson)" OFF)
option(CORE_LOGGER_BUILD_EXAMPLES "Build example programs" ON)
option(CORE_LOGGER_BUILD_TESTS "Build automated tests" ON)

set(CORE_LOGGER_ARCHITECTURE "" CACHE STRING "Target architecture")
set_property(CACHE CORE_LOGGER_ARCHITECTURE PROPERTY STRINGS x86 x64 arm64)

if(NOT CORE_LOGGER_ARCHITECTURE)
    if(CMAKE_VS_PLATFORM_NAME)
        set(_core_logger_architecture "${CMAKE_VS_PLATFORM_NAME}")
    else()
        set(_core_logger_architecture "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
else()
    set(_core_logger_architecture "${CORE_LOGGER_ARCHITECTURE}")
endif()

string(TOLOWER "${_core_logger_architecture}" _core_logger_architecture)
if(_core_logger_architecture STREQUAL "win32" OR
   _core_logger_architecture MATCHES "^(x86|i[3-6]86)$")
    set(CORE_LOGGER_ARCHITECTURE "x86")
elseif(_core_logger_architecture MATCHES "^(x64|amd64|x86_64)$")
    set(CORE_LOGGER_ARCHITECTURE "x64")
elseif(_core_logger_architecture MATCHES "^(arm64|aarch64)$")
    set(CORE_LOGGER_ARCHITECTURE "arm64")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(CORE_LOGGER_ARCHITECTURE "x64")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 4)
    set(CORE_LOGGER_ARCHITECTURE "x86")
else()
    message(FATAL_ERROR
        "Unable to determine target architecture. Set CORE_LOGGER_ARCHITECTURE to x86, x64, or arm64.")
endif()

if(CMAKE_VS_PLATFORM_NAME)
    string(TOLOWER "${CMAKE_VS_PLATFORM_NAME}" _core_logger_vs_platform)
    if(_core_logger_vs_platform STREQUAL "win32")
        set(_core_logger_vs_platform "x86")
    elseif(_core_logger_vs_platform STREQUAL "amd64")
        set(_core_logger_vs_platform "x64")
    endif()
    if(NOT _core_logger_vs_platform STREQUAL CORE_LOGGER_ARCHITECTURE)
        message(FATAL_ERROR
            "CORE_LOGGER_ARCHITECTURE (${CORE_LOGGER_ARCHITECTURE}) does not match the Visual Studio platform (${CMAKE_VS_PLATFORM_NAME}).")
    endif()
endif()

add_library(core_logger INTERFACE)
add_library(core_logger::core_logger ALIAS core_logger)

target_include_directories(core_logger INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(core_logger INTERFACE cxx_std_20)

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
    "${CMAKE_CURRENT_BINARY_DIR}/core-loggerConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core-logger
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/core-loggerConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/core-loggerConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/core-loggerConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/core-logger
)

if(CORE_LOGGER_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(CORE_LOGGER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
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

set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME
    "${PROJECT_NAME}-${PROJECT_VERSION}-${CORE_LOGGER_ARCHITECTURE}")
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_INSTALL_PREFIX}")
set(CPACK_GENERATOR "ZIP")
include(CPack)

message(STATUS "")
message(STATUS "========================================")
message(STATUS "core-logger Configuration")
message(STATUS "========================================")
message(STATUS "Version:        ${PROJECT_VERSION}")
message(STATUS "Build Type:     N/A (Header-only)")
message(STATUS "C++ Standard:   C++20")
message(STATUS "Architecture:   ${CORE_LOGGER_ARCHITECTURE}")
message(STATUS "JSON Support:   ${CORE_LOGGER_JSON_SUPPORT}")
message(STATUS "Build Tests:    ${CORE_LOGGER_BUILD_TESTS}")
message(STATUS "Build Examples: ${CORE_LOGGER_BUILD_EXAMPLES}")
message(STATUS "========================================")
message(STATUS "")

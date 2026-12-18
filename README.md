# core-logger

[![Version](https://img.shields.io/badge/version-0.9.0-blue.svg)](https://github.com/Strg-Alt-Entf-0x00/core-logger)
[![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial-blue.svg)](LICENSE)
[![CI](https://github.com/Strg-Alt-Entf-0x00/core-logger/actions/workflows/ci.yml/badge.svg)](https://github.com/Strg-Alt-Entf-0x00/core-logger/actions/workflows/ci.yml)
[![C++](https://img.shields.io/badge/C++-20-orange.svg)](https://isocpp.org/)

`core-logger` is a header-only C++20 logging library. Its C++ namespace is
`core_logger`, and its CMake target is `core_logger::core_logger`.

The logger supports TRACE, DEBUG, INFO, WARNING, ERROR, and CRITICAL levels,
runtime level filtering, source locations, console output, file output with
size-based rotation, and optional JSON Lines output.

## Requirements

- CMake 3.20 or newer
- A compiler with C++20 support
- Windows, Linux, or macOS

Windows builds support x86, x64, and ARM64 targets.

## Build

On Windows, use the build script to build, test, install, and package a target
architecture:

```powershell
.\build.ps1 -Architecture x64
.\build.ps1 -Architecture arm64
```

Use `x86` in place of `x64` to build for 32-bit Windows. The default
configuration is Release; pass `-Configuration Debug` for a Debug build.

To enable JSON logging, pass `-JsonSupport`. This fetches yyjson during
configuration. Applications using an installed JSON-enabled package must have
the yyjson CMake package available as well.

## CMake integration

After installation, locate and link the exported target:

```cmake
find_package(core-logger CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE core_logger::core_logger)
```

The public header is:

```cpp
#include <core_logger/logger.hpp>
```

## Basic usage

```cpp
#include <core_logger/logger.hpp>

int main() {
    core_logger::LogConfig config;
    config.min_level = core_logger::LogLevel::Info;
    config.console_output = true;
    config.colored_output = false;
    core_logger::Logger::instance().initialize(config);

    CORE_LOGGER_INFO("Application started");
    CORE_LOGGER_INFOF("Loaded %d configuration items", 42);
    CORE_LOGGER_WARNING("Using the default configuration");
    CORE_LOGGER_INFO_LOC("Initialization complete");
}
```

The `*F` macros use `std::snprintf`-style format strings; supply arguments that
match the format specifiers. Messages below `min_level` are filtered before
their formatting arguments are evaluated.

## File output

File output creates parent directories as needed. Configuration and file I/O
failures are reported as exceptions.

```cpp
core_logger::LogConfig config;
config.console_output = true;
config.file_output = true;
config.log_file_path = "logs/application.log";
config.max_file_size_bytes = 10 * 1024 * 1024;
config.max_files = 5;

core_logger::Logger::instance().initialize(config);
CORE_LOGGER_INFO("Writing to the console and log file");
core_logger::Logger::instance().flush();
```

`max_files` is the maximum number of rotated files retained in addition to the
current log file.

## JSON Lines output

JSON logging requires a build configured with `CORE_LOGGER_JSON_SUPPORT=ON`.
Enable file output and set `json_format`:

```cpp
core_logger::LogConfig config;
config.file_output = true;
config.log_file_path = "logs/application.jsonl";
config.json_format = true;
core_logger::Logger::instance().initialize(config);
CORE_LOGGER_INFO("JSON Lines output");
```

## License

This project is distributed under the
[PolyForm Noncommercial License 1.0.0](LICENSE).

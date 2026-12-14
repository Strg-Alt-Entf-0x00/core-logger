# Core Logger

[![Version](https://img.shields.io/badge/version-0.9.0-blue.svg)](https://github.com/Strg-Alt-Entf-0x00/core-logger)
[![License](https://img.shields.io/badge/license-PolyForm%20Noncommercial-blue.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C++-20-orange.svg)](https://isocpp.org/)

Professional C++20 logging library. Header-only and thread-safe. The package is named `core-logger`, with the C++ namespace `core_logger` and CMake target `core_logger::core_logger`.

## Features

- **Header-Only** - No compilation, just `#include <core_logger/logger.hpp>`
- **Runtime Level Filtering** - Messages below the configured level are skipped before formatting
- **C++20 Modern** - Uses `std::source_location`, concepts, and `std::format`
- **Thread-Safe** - Singleton with mutex protection
- **Multiple Levels** - TRACE, DEBUG, INFO, WARNING, ERROR, CRITICAL
- **Colored Output** - ANSI colors for console (optional)
- **File Rotation** - Automatic log rotation by size
- **JSON File Output** - Optional JSON Lines output using yyjson
- **Printf-Style** - Familiar formatting with `printf` syntax

## Requirements

- **CMake**: 3.20 or higher
- **Compiler**: A compiler with C++20 support
- **Platform**: Windows, Linux, macOS

## Quick Start

### Build and installation

Build the example and install the CMake package with:

```powershell
.\build.ps1
```

### Basic Usage

```cpp
#include <core_logger/logger.hpp>

int main() {
    // Initialize logger (once at startup)
    core_logger::LogConfig config;
    config.min_level = core_logger::LogLevel::Info;
    config.console_output = true;
    config.colored_output = true;
    core_logger::Logger::instance().initialize(config);
    
    // Use logging macros (most common)
    CORE_LOGGER_INFO("Application started");
    CORE_LOGGER_INFOF("Loaded %d configuration items", 42);
    CORE_LOGGER_WARNINGF("Using fallback device: %s", "CPU");
    CORE_LOGGER_ERROR("Critical failure occurred");
    
    return 0;
}
```

### Logging Macros (Recommended API)

**Printf-Style (Most Common):**
```cpp
CORE_LOGGER_INFOF("Processing file: %s", filename.c_str());
CORE_LOGGER_DEBUGF("Memory usage: %zu MB", memory_mb);
CORE_LOGGER_ERRORF("Failed to load: %s (code: %d)", path, error_code);
```

**Simple String:**
```cpp
CORE_LOGGER_INFO("Application initialized");
CORE_LOGGER_WARNING("Low disk space");
CORE_LOGGER_ERROR("Database connection lost");
```

**With Source Location (Debugging):**
```cpp
CORE_LOGGER_INFO_LOC("Checkpoint reached");  // Adds file:line info
CORE_LOGGER_ERROR_LOC("Assertion failed");
```

**Conditional Logging:**
```cpp
CORE_LOGGER_INFO_IF(verbose, "Detailed information");
CORE_LOGGER_ERROR_IF(failed, "Operation failed");
```

### CMake Integration

```cmake
include(FetchContent)
FetchContent_Declare(core_logger
    GIT_REPOSITORY https://github.com/Strg-Alt-Entf-0x00/core-logger.git
    GIT_TAG main
)
FetchContent_MakeAvailable(core_logger)
target_link_libraries(your_app PRIVATE core_logger::core_logger)
```

For an installed package:

```cmake
find_package(core-logger CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE core_logger::core_logger)
```

JSON file output is optional and disabled by default. Enable it when configuring
the project with `-DCORE_LOGGER_JSON_SUPPORT=ON`, then set
`config.json_format = true` together with file output.

## Complete API Reference

### Log Levels

| Level | Macro | Usage |
|-------|-------|-------|
| TRACE | `CORE_LOGGER_TRACEF(...)` | Finest granularity, detailed traces |
| DEBUG | `CORE_LOGGER_DEBUGF(...)` | Development/debugging info |
| INFO | `CORE_LOGGER_INFOF(...)` | Normal operational messages |
| WARNING | `CORE_LOGGER_WARNINGF(...)` | Warning conditions |
| ERROR | `CORE_LOGGER_ERRORF(...)` | Error conditions |
| CRITICAL | `CORE_LOGGER_CRITICALF(...)` | Critical/fatal errors |

### Macro Variants

**Printf-Style (Recommended):**
- `CORE_LOGGER_TRACEF(...)` - Trace with formatting
- `CORE_LOGGER_DEBUGF(...)` - Debug with formatting
- `CORE_LOGGER_INFOF(...)` - Info with formatting Most common
- `CORE_LOGGER_WARNINGF(...)` - Warning with formatting
- `CORE_LOGGER_ERRORF(...)` - Error with formatting
- `CORE_LOGGER_CRITICALF(...)` - Critical with formatting

**Simple String:**
- `CORE_LOGGER_TRACE(msg)` - Trace without formatting
- `CORE_LOGGER_DEBUG(msg)` - Debug without formatting
- `CORE_LOGGER_INFO(msg)` - Info without formatting
- `CORE_LOGGER_WARNING(msg)` - Warning without formatting
- `CORE_LOGGER_ERROR(msg)` - Error without formatting
- `CORE_LOGGER_CRITICAL(msg)` - Critical without formatting

**With Source Location:**
- `CORE_LOGGER_INFO_LOC(msg)` - Adds `[file:line]` to output
- `CORE_LOGGER_ERROR_LOC(msg)` - Adds `[file:line]` to output

**Conditional:**
- `CORE_LOGGER_INFO_IF(cond, msg)` - Log only if condition is true
- `CORE_LOGGER_ERROR_IF(cond, msg)` - Log only if condition is true

## Advanced Configuration

### File Logging with Rotation

When file output is enabled, provide a non-empty `log_file_path` and non-zero
values for `max_file_size_bytes` and `max_files`. Invalid file-rotation
configuration throws `std::invalid_argument`.

```cpp
core_logger::LogConfig config;
config.min_level = core_logger::LogLevel::Debug;
config.console_output = true;
config.file_output = true;
config.log_file_path = "logs/app.log";
config.max_file_size_bytes = 10 * 1024 * 1024;  // 10 MB
config.max_files = 5;  // Keep 5 rotated files

core_logger::Logger::instance().initialize(config);

// Logs to both console and file
CORE_LOGGER_INFOF("Application version: %s", VERSION);
```

### Colored Console Output

```cpp
core_logger::LogConfig config;
config.colored_output = true;  // Enable ANSI colors

core_logger::Logger::instance().initialize(config);

// Colors automatically applied:
// TRACE   = White
// DEBUG   = Cyan
// INFO    = Green
// WARNING = Yellow
// ERROR   = Red
// CRITICAL = Magenta
```

### Dynamic Level Changes

```cpp
// Change log level at runtime
core_logger::Logger::instance().set_level(core_logger::LogLevel::Debug);

// Check current level
auto level = core_logger::Logger::instance().get_level();

// Check if level is enabled (for expensive operations)
if (core_logger::should_log(core_logger::LogLevel::Debug)) {
    std::string expensive_data = gather_debug_info();
    CORE_LOGGER_DEBUGF("Debug: %s", expensive_data.c_str());
}
```

## Performance

### Runtime Level Filtering

Messages below the configured minimum level are filtered before formatting:

```cpp
// With min_level = INFO, this message is skipped at runtime:
CORE_LOGGER_DEBUGF("Expensive: %s", heavy_computation().c_str());
// heavy_computation() is not called because the macro checks the level first.
```

No benchmark results are published in this repository.

## Examples

### Example 1: Basic Application Logging

```cpp
#include <core_logger/logger.hpp>

int main() {
    // Initialize
    core_logger::LogConfig config;
    config.min_level = core_logger::LogLevel::Info;
    core_logger::Logger::instance().initialize(config);
    
    CORE_LOGGER_INFO("Application starting...");
    
    try {
        // Your code here
        CORE_LOGGER_INFOF("Processing %d items", item_count);
        
    } catch (const std::exception& e) {
        CORE_LOGGER_ERRORF("Exception caught: %s", e.what());
        return 1;
    }
    
    CORE_LOGGER_INFO("Application completed successfully");
    return 0;
}
```

### Example 2: Library Integration

```cpp
// my_library.h
#pragma once
#include <core_logger/logger.hpp>

class MyLibrary {
public:
    void process(const std::string& data) {
        CORE_LOGGER_INFOF("Processing data: %s", data.c_str());
        
        if (data.empty()) {
            CORE_LOGGER_WARNING("Empty data received");
            return;
        }
        
        // Process...
        CORE_LOGGER_DEBUGF("Data processed: %zu bytes", data.size());
    }
};
```

### Example 3: Conditional Expensive Logging

```cpp
// Only gather debug info if DEBUG level is enabled
if (core_logger::should_log(core_logger::LogLevel::Debug)) {
    auto debug_info = gather_expensive_debug_data();
    CORE_LOGGER_DEBUGF("Debug info: %s", debug_info.c_str());
}
// If DEBUG is disabled, gather_expensive_debug_data() is not called.
```

## Project Structure

```
core-logger/
├── include/
│   └── core_logger/
│       └── logger.hpp           # Complete implementation (header-only)
├── cmake/
│   └── core-logger-config.cmake.in
├── examples/
│   ├── basic_logging.cpp
│   └── CMakeLists.txt
├── build.ps1
├── CMakeLists.txt
├── CHANGELOG.md                 # Version history and breaking changes
├── README.md                    # This file
├── LICENSE
└── THIRD_PARTY_NOTICES.md       # Notices for optional third-party dependencies
```

## FAQ

**Q: Why header-only?**  
A: Consumers can include the public header and link the CMake interface target; no separate logger binary is needed.

**Q: Is it thread-safe?**  
A: Yes, singleton with mutex protection.

**Q: Performance impact?**  
A: Messages below the configured level are skipped before formatting. No benchmark results are currently published.

**Q: Can I use it in a library?**  
A: Yes! Header-only design makes it perfect for libraries.

**Q: Why printf-style instead of fmt/std::format?**  
A: The logging API uses `std::snprintf`-style formatting. JSON output is the only optional feature that requires an external dependency.

## License

This project is distributed under the
[PolyForm Noncommercial License 1.0.0](LICENSE).

Commercial licensing inquiries can be sent to the
[project owner](https://github.com/Strg-Alt-Entf-0x00).

## Credits

Design references include **spdlog**, **plog**, and **glog**.

---

- **Project**: `core-logger`
- **Version**: 0.9.0
- **Last Updated**: 2026-12-14


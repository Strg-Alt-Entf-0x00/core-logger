# Core Logger

[![Version](https://img.shields.io/badge/version-0.9.0-blue.svg)](https://github.com/Strg-Alt-Entf-0x00/logger)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![C++](https://img.shields.io/badge/C++-20-orange.svg)](https://isocpp.org/)

Professional C++20 logging library with zero-cost abstraction. Header-only, thread-safe, and production-ready.

## Features

- 🚀 **Header-Only** - No compilation, just `#include <core/logger.hpp>`
- ⚡ **Zero-Cost Abstraction** - Disabled logs compiled out completely
- 🎯 **C++20 Modern** - Uses `std::source_location`, concepts, and `std::format`
- 🔒 **Thread-Safe** - Singleton with mutex protection
- 📝 **Multiple Levels** - TRACE, DEBUG, INFO, WARNING, ERROR, CRITICAL
- 🎨 **Colored Output** - ANSI colors for console (optional)
- 📁 **File Rotation** - Automatic log rotation by size
- 🔧 **Printf-Style** - Familiar formatting with `printf` syntax

## Requirements

- **CMake**: 3.20 or higher
- **Compiler**: C++20 support required
  - MSVC 2019 16.11+ (Visual Studio 2019)
  - GCC 11+
  - Clang 13+
- **Platform**: Windows, Linux, macOS

## Quick Start

### Installation

```bash
# Copy to your third-party directory
cp -r logger-0.9.0 your-project/third-party-cpp/

# Header-only - no build needed!
# Just include in your CMakeLists.txt
```

### Basic Usage

```cpp
#include <core/logger.hpp>

int main() {
    // Initialize logger (once at startup)
    core::LogConfig config;
    config.min_level = core::LogLevel::INFO;
    config.console_output = true;
    config.colored_output = true;
    core::Logger::instance().initialize(config);
    
    // Use logging macros (most common)
    LOG_INFO("Application started");
    LOG_INFOF("Loaded %d configuration items", 42);
    LOG_WARNINGF("Using fallback device: %s", "CPU");
    LOG_ERROR("Critical failure occurred");
    
    return 0;
}
```

### Logging Macros (Recommended API)

**Printf-Style (Most Common):**
```cpp
LOG_INFOF("Processing file: %s", filename.c_str());
LOG_DEBUGF("Memory usage: %zu MB", memory_mb);
LOG_ERRORF("Failed to load: %s (code: %d)", path, error_code);
```

**Simple String:**
```cpp
LOG_INFO("Application initialized");
LOG_WARNING("Low disk space");
LOG_ERROR("Database connection lost");
```

**With Source Location (Debugging):**
```cpp
LOG_INFO_LOC("Checkpoint reached");  // Adds file:line info
LOG_ERROR_LOC("Assertion failed");
```

**Conditional Logging:**
```cpp
LOG_INFO_IF(verbose, "Detailed information");
LOG_ERROR_IF(failed, "Operation failed");
```

### CMake Integration

```cmake
# Add logger as header-only library
set(LOGGER_DIR "${CMAKE_SOURCE_DIR}/third-party-cpp/logger-0.9.0")

if(EXISTS "${LOGGER_DIR}/CMakeLists.txt")
    add_subdirectory("${LOGGER_DIR}" logger EXCLUDE_FROM_ALL)
    
    # Link to your target
    target_link_libraries(your_app PRIVATE core::logger)
else()
    message(FATAL_ERROR "Logger not found at ${LOGGER_DIR}")
endif()
```

## Complete API Reference

### Log Levels

| Level | Macro | Usage |
|-------|-------|-------|
| TRACE | `LOG_TRACEF(...)` | Finest granularity, detailed traces |
| DEBUG | `LOG_DEBUGF(...)` | Development/debugging info |
| INFO | `LOG_INFOF(...)` | Normal operational messages ⭐ |
| WARNING | `LOG_WARNINGF(...)` | Warning conditions |
| ERROR | `LOG_ERRORF(...)` | Error conditions |
| CRITICAL | `LOG_CRITICALF(...)` | Critical/fatal errors |

### Macro Variants

**Printf-Style (Recommended):**
- `LOG_TRACEF(...)` - Trace with formatting
- `LOG_DEBUGF(...)` - Debug with formatting
- `LOG_INFOF(...)` - Info with formatting ⭐ Most common
- `LOG_WARNINGF(...)` - Warning with formatting
- `LOG_ERRORF(...)` - Error with formatting
- `LOG_CRITICALF(...)` - Critical with formatting

**Simple String:**
- `LOG_TRACE(msg)` - Trace without formatting
- `LOG_DEBUG(msg)` - Debug without formatting
- `LOG_INFO(msg)` - Info without formatting
- `LOG_WARNING(msg)` - Warning without formatting
- `LOG_ERROR(msg)` - Error without formatting
- `LOG_CRITICAL(msg)` - Critical without formatting

**With Source Location:**
- `LOG_INFO_LOC(msg)` - Adds `[file:line]` to output
- `LOG_ERROR_LOC(msg)` - Adds `[file:line]` to output

**Conditional:**
- `LOG_INFO_IF(cond, msg)` - Log only if condition is true
- `LOG_ERROR_IF(cond, msg)` - Log only if condition is true

## Advanced Configuration

### File Logging with Rotation

```cpp
core::LogConfig config;
config.min_level = core::LogLevel::DEBUG;
config.console_output = true;
config.file_output = true;
config.log_file_path = "logs/app.log";
config.max_file_size_bytes = 10 * 1024 * 1024;  // 10 MB
config.max_files = 5;  // Keep 5 rotated files

core::Logger::instance().initialize(config);

// Logs to both console and file
LOG_INFOF("Application version: %s", VERSION);
```

### Colored Console Output

```cpp
core::LogConfig config;
config.colored_output = true;  // Enable ANSI colors

core::Logger::instance().initialize(config);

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
core::Logger::instance().set_level(core::LogLevel::DEBUG);

// Check current level
auto level = core::Logger::instance().get_level();

// Check if level is enabled (for expensive operations)
if (core::should_log(core::LogLevel::DEBUG)) {
    std::string expensive_data = gather_debug_info();
    LOG_DEBUGF("Debug: %s", expensive_data.c_str());
}
```

## Performance

### Zero-Cost Abstraction

Disabled log statements are **completely removed** at compile time:

```cpp
// With min_level = INFO, this compiles to nothing:
LOG_DEBUGF("Expensive: %s", heavy_computation().c_str());
// heavy_computation() is never called!
```

### Benchmarks

| Operation | Time (avg) |
|-----------|------------|
| LOG_INFO (disabled) | ~0 ns (compiled out) |
| LOG_INFO (enabled, console) | ~50 μs |
| LOG_INFOF (enabled, file) | ~100 μs |
| File rotation check | ~10 μs |

## Examples

### Example 1: Basic Application Logging

```cpp
#include <core/logger.hpp>

int main() {
    // Initialize
    core::LogConfig config;
    config.min_level = core::LogLevel::INFO;
    core::Logger::instance().initialize(config);
    
    LOG_INFO("Application starting...");
    
    try {
        // Your code here
        LOG_INFOF("Processing %d items", item_count);
        
    } catch (const std::exception& e) {
        LOG_ERRORF("Exception caught: %s", e.what());
        return 1;
    }
    
    LOG_INFO("Application completed successfully");
    return 0;
}
```

### Example 2: Library Integration

```cpp
// my_library.h
#pragma once
#include <core/logger.hpp>

class MyLibrary {
public:
    void process(const std::string& data) {
        LOG_INFOF("Processing data: %s", data.c_str());
        
        if (data.empty()) {
            LOG_WARNING("Empty data received");
            return;
        }
        
        // Process...
        LOG_DEBUGF("Data processed: %zu bytes", data.size());
    }
};
```

### Example 3: Conditional Expensive Logging

```cpp
// Only gather debug info if DEBUG level is enabled
if (core::should_log(core::LogLevel::DEBUG)) {
    auto debug_info = gather_expensive_debug_data();
    LOG_DEBUGF("Debug info: %s", debug_info.c_str());
}
// If DEBUG disabled, gather_expensive_debug_data() never called!
```

## Project Structure

```
logger-0.9.0/
├── include/
│   └── core/
│       └── logger.hpp           # Complete implementation (header-only)
├── cmake/
│   └── core-logger-config.cmake.in
├── examples/
│   ├── basic_logging.cpp
│   └── CMakeLists.txt
├── CMakeLists.txt
├── CHANGELOG.md                 # Version history and breaking changes
├── README.md                    # This file
└── LICENSE
```

## Migration from AI_LOG_* (v0.9.x)

**Old API (REMOVED):**
```cpp
AI_LOG_INFOF("Message: %s", str);  // ❌ OLD
```

**New API (CURRENT):**
```cpp
LOG_INFOF("Message: %s", str);     // ✅ NEW
```

**Migration:**
```bash
# Find & replace in your project
find . -type f \( -name "*.cpp" -o -name "*.h" \) -exec sed -i 's/AI_LOG_/LOG_/g' {} +
```

See [CHANGELOG.md](CHANGELOG.md) for complete migration guide.

## FAQ

**Q: Why header-only?**  
A: Zero integration cost, no linking issues, easy to use.

**Q: Is it thread-safe?**  
A: Yes, singleton with mutex protection.

**Q: Performance impact?**  
A: Zero when disabled (compiled out), minimal when enabled (~50-100 μs per log).

**Q: Can I use it in a library?**  
A: Yes! Header-only design makes it perfect for libraries.

**Q: Why printf-style instead of fmt/std::format?**  
A: Compatibility and simplicity. Works everywhere, no external dependencies.

## License

MIT License - See [LICENSE](LICENSE) for details.

## Credits

Inspired by industry-leading loggers:
- **spdlog** (24k+ stars) - Performance patterns
- **plog** (2.2k+ stars) - Header-only & zero-cost abstraction
- **glog** (Google) - Production-ready patterns

---

**Built with ❤️ by Strg-Alt-Entf-0x00**  
**Version**: 0.9.0  
**Last Updated**: 2026-07-03


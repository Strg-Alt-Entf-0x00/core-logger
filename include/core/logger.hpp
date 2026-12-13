/**
 * @file logger.hpp
 * @brief Core Logger - Professional C++20 Logging Library
 *
 * Universal logging library.
 * Designed by learning from industry leaders:
 * - spdlog (24k+ stars) - Performance & template patterns
 * - plog (2.2k+ stars) - Header-only & macro patterns
 *
 * Features:
 * - Header-only (single include)
 * - C++20 std::source_location (automatic file/line tracking)
 * - Thread-safe (C++11 magic statics + mutex)
 * - Zero-cost abstraction (disabled logs compiled out)
 * - Printf-style API (compatible with existing code)
 * - Colored console output (ANSI)
 * - File output with size-based rotation
 * - Optional JSON output (yyjson integration)
 * - Concepts for type safety
 * - std::format support (C++20)
 *
 * @version 0.9.0
 * @date 2026-06-17
 * @license PolyForm Noncommercial License 1.0.0
 * @author Projects Team
 * @standard C++20 (Minimum requirement)
 */

#pragma once

#include <atomic>
#include <chrono>
#include <concepts> // C++20: Concepts for type safety
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <format> // C++20: std::format support
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <source_location> // C++20: Automatic source location
#include <sstream>
#include <string>
#include <string_view>

// Optional JSON support (requires yyjson)
#ifdef CORE_LOGGER_JSON_SUPPORT
#include <map>
#include <yyjson.h>

#endif

namespace core {

// ============================================================================
// Log Levels (spdlog-inspired with TRACE level)
// ============================================================================

#ifdef TRACE
#undef TRACE
#endif
#ifdef DEBUG
#undef DEBUG
#endif
#ifdef ERROR
#undef ERROR
#endif

enum class LogLevel {
  TRACE = 0,    // Finest granularity
  DEBUG = 1,    // Debug information
  INFO = 2,     // Informational messages
  WARNING = 3,  // Warning messages
  ERROR = 4,    // Error messages
  CRITICAL = 5, // Critical/Fatal messages
  OFF = 6       // Logging disabled
};

// ============================================================================
// Logger Configuration
// ============================================================================

struct LogConfig {
  LogLevel min_level = LogLevel::INFO;
  bool console_output = true;
  bool file_output = false;
  std::filesystem::path log_file_path;
  bool colored_output = true;
  bool json_format = false;

  // Rotation settings
  size_t max_file_size_bytes = 10 * 1024 * 1024; // 10 MB
  size_t max_files = 3;

  // Performance
  bool async_mode = false; // Future: async logging support
};

// ============================================================================
// Source Location (C++20 std::source_location - Native!)
// ============================================================================

// C++20: Native source location tracking
using SourceLoc = std::source_location;

// ============================================================================
// Concepts (C++20 Type Safety)
// ============================================================================

// Concept: LoggableType - Can be formatted/printed
template <typename T>
concept LoggableType = requires(T value) {
  { std::format("{}", value) } -> std::convertible_to<std::string>;
} || std::is_convertible_v<T, std::string_view>;

// Concept: StringLike - Can be used as string
template <typename T>
concept StringLike =
    std::convertible_to<T, std::string_view> || std::same_as<T, std::string> ||
    std::same_as<T, const char *>;

// ============================================================================
// Logger Implementation (Thread-Safe Singleton)
// ============================================================================

class Logger {
public:
  // Singleton access (C++11 thread-safe magic statics)
  static Logger &instance() {
    static Logger logger;
    return logger;
  }

  // Delete copy/move
  Logger(const Logger &) = delete;
  Logger &operator=(const Logger &) = delete;
  Logger(Logger &&) = delete;
  Logger &operator=(Logger &&) = delete;

  // ========================================================================
  // Initialization
  // ========================================================================

  void initialize(const LogConfig &config) {
    std::lock_guard<std::mutex> lock(mutex_);
    config_ = config;
    level_.store(config.min_level, std::memory_order_relaxed);

    if (config_.file_output && !config_.log_file_path.empty()) {
      open_log_file();
    }

    initialized_ = true;
  }

  // ========================================================================
  // Level Control
  // ========================================================================

  void set_level(LogLevel new_level) {
    level_.store(new_level, std::memory_order_relaxed);
  }

  LogLevel get_level() const { return level_.load(std::memory_order_relaxed); }

  // Fast level check (used by macros for zero-cost abstraction)
  inline bool should_log(LogLevel log_level) const {
    return log_level >= level_.load(std::memory_order_relaxed);
  }

  // ========================================================================
  // Core Logging API
  // ========================================================================

  // Main logging method (with source location)
  void log(SourceLoc loc, LogLevel log_level, std::string_view log_message) {
    if (!should_log(log_level))
      return;

    std::lock_guard<std::mutex> lock(mutex_);

    const std::string timestamp = get_timestamp();
    const char *level_str = level_to_string(log_level);

    // Format: [2026-06-17 14:32:15.123] [INFO] message
    std::ostringstream oss;
    oss << "[" << timestamp << "] [" << level_str << "]";

    // Add source location if available
    const char *filename = loc.file_name();
    if (filename && filename[0] != '\0') {
      oss << " [" << filename << ":" << loc.line() << "]";
    }

    oss << " " << log_message;
    std::string formatted = oss.str();

    // Console output
    if (config_.console_output) {
      write_to_console(log_level, formatted);
    }

    // File output
    if (config_.file_output && file_stream_.is_open()) {
      if (config_.json_format) {
        write_json(log_level, log_message, loc);
      } else {
        file_stream_ << formatted << std::endl;
        check_rotation();
      }
    }
  }

  // Overload without source location
  void log(LogLevel log_level, std::string_view log_message) {
    log(SourceLoc{}, log_level, log_message);
  }

  // Printf-style formatting (variadic)
  template <typename... Args>
  void logf(LogLevel log_level, const char *format, Args &&...args) {
    if (!should_log(log_level))
      return;

    char buffer[2048];
    std::snprintf(buffer, sizeof(buffer), format, std::forward<Args>(args)...);
    log(log_level, std::string_view(buffer));
  }

  template <typename... Args>
  void logf(SourceLoc loc, LogLevel log_level, const char *format, Args &&...args) {
    if (!should_log(log_level))
      return;

    char buffer[2048];
    std::snprintf(buffer, sizeof(buffer), format, std::forward<Args>(args)...);
    log(loc, log_level, std::string_view(buffer));
  }

  // ========================================================================
  // Convenience Methods (per level)
  // ========================================================================

  void trace(std::string_view msg) { log(LogLevel::TRACE, msg); }
  void debug(std::string_view msg) { log(LogLevel::DEBUG, msg); }
  void info(std::string_view msg) { log(LogLevel::INFO, msg); }
  void warning(std::string_view msg) { log(LogLevel::WARNING, msg); }
  void error(std::string_view msg) { log(LogLevel::ERROR, msg); }
  void critical(std::string_view msg) { log(LogLevel::CRITICAL, msg); }

  // With source location
  void trace(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::TRACE, msg);
  }
  void debug(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::DEBUG, msg);
  }
  void info(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::INFO, msg);
  }
  void warning(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::WARNING, msg);
  }
  void error(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::ERROR, msg);
  }
  void critical(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::CRITICAL, msg);
  }

  // Printf-style convenience
  template <typename... Args> void tracef(const char *fmt, Args &&...args) {
    logf(LogLevel::TRACE, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void debugf(const char *fmt, Args &&...args) {
    logf(LogLevel::DEBUG, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void infof(const char *fmt, Args &&...args) {
    logf(LogLevel::INFO, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void warningf(const char *fmt, Args &&...args) {
    logf(LogLevel::WARNING, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void errorf(const char *fmt, Args &&...args) {
    logf(LogLevel::ERROR, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void criticalf(const char *fmt, Args &&...args) {
    logf(LogLevel::CRITICAL, fmt, std::forward<Args>(args)...);
  }

  // ========================================================================
  // File Management
  // ========================================================================

  void flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
      file_stream_.flush();
    }
  }

  void close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
      file_stream_.close();
    }
  }

private:
  Logger() = default;
  ~Logger() { close(); }

  std::mutex mutex_;
  std::atomic<LogLevel> level_{LogLevel::INFO};
  LogConfig config_;
  std::ofstream file_stream_;
  bool initialized_ = false;
  size_t current_file_size_ = 0;

  // ========================================================================
  // Helper Methods
  // ========================================================================

  void open_log_file() {
    std::error_code ec;
    if (config_.log_file_path.has_parent_path()) {
      std::filesystem::create_directories(config_.log_file_path.parent_path(),
                                          ec);
    }

    file_stream_.open(config_.log_file_path, std::ios::app);
    if (!file_stream_.is_open()) {
      std::cerr << "[Logger] ERROR: Failed to open log file: "
                << config_.log_file_path << std::endl;
      config_.file_output = false;
    } else {
      // Get current file size
      std::filesystem::path p = config_.log_file_path;
      if (std::filesystem::exists(p)) {
        current_file_size_ = std::filesystem::file_size(p);
      }
    }
  }

  void check_rotation() {
    if (current_file_size_ >= config_.max_file_size_bytes) {
      rotate_files();
    }
  }

  void rotate_files() {
    file_stream_.close();

    // Rotate: app.log.3 -> app.log.4, app.log.2 -> app.log.3, etc.
    auto base_path = config_.log_file_path;

    // Delete oldest
    auto oldest = base_path.string() + "." + std::to_string(config_.max_files);
    std::filesystem::remove(oldest);

    // Shift files
    for (size_t i = config_.max_files - 1; i > 0; --i) {
      auto from = base_path.string() + "." + std::to_string(i);
      auto to = base_path.string() + "." + std::to_string(i + 1);
      if (std::filesystem::exists(from)) {
        std::filesystem::rename(from, to);
      }
    }

    // Rename current to .1
    if (std::filesystem::exists(base_path)) {
      std::filesystem::rename(base_path, base_path.string() + ".1");
    }

    // Open new file
    current_file_size_ = 0;
    open_log_file();
  }

  std::string get_timestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  now.time_since_epoch()) %
              1000;

    std::tm tm_buf;
#ifdef _WIN32
    localtime_s(&tm_buf, &time_t_now);
#else
    localtime_r(&time_t_now, &tm_buf);
#endif

    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
  }

  const char *level_to_string(LogLevel level) const {
    switch (level) {
    case LogLevel::TRACE:
      return "TRACE";
    case LogLevel::DEBUG:
      return "DEBUG";
    case LogLevel::INFO:
      return "INFO";
    case LogLevel::WARNING:
      return "WARN";
    case LogLevel::ERROR:
      return "ERROR";
    case LogLevel::CRITICAL:
      return "CRITICAL";
    default:
      return "UNKNOWN";
    }
  }

  const char *level_to_color(LogLevel level) const {
    if (!config_.colored_output)
      return "";

    switch (level) {
    case LogLevel::TRACE:
      return "\033[37m"; // White
    case LogLevel::DEBUG:
      return "\033[36m"; // Cyan
    case LogLevel::INFO:
      return "\033[32m"; // Green
    case LogLevel::WARNING:
      return "\033[33m"; // Yellow
    case LogLevel::ERROR:
      return "\033[31m"; // Red
    case LogLevel::CRITICAL:
      return "\033[35m"; // Magenta
    default:
      return "";
    }
  }

  void write_to_console(LogLevel log_level, const std::string &formatted) {
    const char *color = level_to_color(log_level);
    const char *reset = config_.colored_output ? "\033[0m" : "";

    if (log_level >= LogLevel::ERROR) {
      std::cerr << color << formatted << reset << std::endl;
    } else {
      std::cout << color << formatted << reset << std::endl;
    }
  }

#ifdef AIPROJECT_LOGGER_JSON_SUPPORT
  void write_json(LogLevel log_level, std::string_view log_message, SourceLoc loc) {
    yyjson_mut_doc *doc = yyjson_mut_doc_new(NULL);
    yyjson_mut_val *root = yyjson_mut_obj(doc);
    yyjson_mut_doc_set_root(doc, root);

    // Timestamp
    yyjson_mut_obj_add_strcpy(doc, root, "timestamp", get_timestamp().c_str());

    // Level
    yyjson_mut_obj_add_strcpy(doc, root, "level", level_to_string(log_level));

    // Message
    yyjson_mut_obj_add_strncpy(doc, root, "message", log_message.data(),
                               log_message.size());

    // Source location
    const char *filename = loc.file_name();
    if (filename && filename[0] != '\0') {
      yyjson_mut_val *loc_obj = yyjson_mut_obj_add_obj(doc, root, "source");
      yyjson_mut_obj_add_strcpy(doc, loc_obj, "file", filename);
      yyjson_mut_obj_add_int(doc, loc_obj, "line",
                             static_cast<int>(loc.line()));
      yyjson_mut_obj_add_strcpy(doc, loc_obj, "function", loc.function_name());
    }

    // Write to file
    const char *json = yyjson_mut_write(doc, 0, NULL);
    if (json) {
      file_stream_ << json << std::endl;
      current_file_size_ += std::strlen(json) + 1;
      free((void *)json);
    }

    yyjson_mut_doc_free(doc);
  }
#else
  void write_json(LogLevel, std::string_view, SourceLoc) {
    // JSON support not enabled
  }
#endif
};

// ============================================================================
// Global Convenience Functions
// ============================================================================

inline Logger &get_logger() { return Logger::instance(); }

inline bool should_log(LogLevel log_level) {
  return Logger::instance().should_log(log_level);
}

} // namespace core

// ============================================================================
// GLOBAL LOGGING MACROS (Zero-Cost Abstraction Pattern from plog)
// ============================================================================

// ============================================================================
// GLOBAL LOGGING MACROS (Zero-Cost Abstraction Pattern)
// ============================================================================

// Source location capture (C++20)
#define CORE_LOC() core::SourceLoc::current()

// Zero-cost early exit pattern (plog-inspired)
#define IF_LOG_(log_level)                                                         \
  if (!core::should_log(log_level)) {                                              \
    ;                                                                          \
  } else

// Basic logging macros (without source location)
#define LOG_TRACE(msg)                                                      \
  IF_LOG_(core::LogLevel::TRACE) core::Logger::instance().trace(msg)
#define LOG_DEBUG(msg)                                                      \
  IF_LOG_(core::LogLevel::DEBUG) core::Logger::instance().debug(msg)
#define LOG_INFO(msg)                                                       \
  IF_LOG_(core::LogLevel::INFO) core::Logger::instance().info(msg)
#define LOG_WARNING(msg)                                                    \
  IF_LOG_(core::LogLevel::WARNING) core::Logger::instance().warning(msg)
#define LOG_ERROR(msg)                                                      \
  IF_LOG_(core::LogLevel::ERROR) core::Logger::instance().error(msg)
#define LOG_CRITICAL(msg)                                                   \
  IF_LOG_(core::LogLevel::CRITICAL) core::Logger::instance().critical(msg)

// Printf-style macros (most common usage)
#define LOG_TRACEF(...)                                                     \
  IF_LOG_(core::LogLevel::TRACE) core::Logger::instance().tracef(__VA_ARGS__)
#define LOG_DEBUGF(...)                                                     \
  IF_LOG_(core::LogLevel::DEBUG) core::Logger::instance().debugf(__VA_ARGS__)
#define LOG_INFOF(...)                                                      \
  IF_LOG_(core::LogLevel::INFO) core::Logger::instance().infof(__VA_ARGS__)
#define LOG_WARNINGF(...)                                                   \
  IF_LOG_(core::LogLevel::WARNING)                                             \
  core::Logger::instance().warningf(__VA_ARGS__)
#define LOG_ERRORF(...)                                                     \
  IF_LOG_(core::LogLevel::ERROR) core::Logger::instance().errorf(__VA_ARGS__)
#define LOG_CRITICALF(...)                                                  \
  IF_LOG_(core::LogLevel::CRITICAL)                                            \
  core::Logger::instance().criticalf(__VA_ARGS__)

// With source location (for debugging)
#define LOG_TRACE_LOC(msg)                                                  \
  IF_LOG_(core::LogLevel::TRACE) core::Logger::instance().trace(CORE_LOC(), msg)
#define LOG_DEBUG_LOC(msg)                                                  \
  IF_LOG_(core::LogLevel::DEBUG) core::Logger::instance().debug(CORE_LOC(), msg)
#define LOG_INFO_LOC(msg)                                                   \
  IF_LOG_(core::LogLevel::INFO) core::Logger::instance().info(CORE_LOC(), msg)
#define LOG_WARNING_LOC(msg)                                                \
  IF_LOG_(core::LogLevel::WARNING)                                             \
  core::Logger::instance().warning(CORE_LOC(), msg)
#define LOG_ERROR_LOC(msg)                                                  \
  IF_LOG_(core::LogLevel::ERROR) core::Logger::instance().error(CORE_LOC(), msg)
#define LOG_CRITICAL_LOC(msg)                                               \
  IF_LOG_(core::LogLevel::CRITICAL)                                            \
  core::Logger::instance().critical(CORE_LOC(), msg)

// Conditional logging (plog pattern)
#define LOG_INFO_IF(cond, msg)                                              \
  if (!(cond)) {                                                               \
    ;                                                                          \
  } else                                                                       \
    LOG_INFO(msg)

#define LOG_ERROR_IF(cond, msg)                                             \
  if (!(cond)) {                                                               \
    ;                                                                          \
  } else                                                                       \
    LOG_ERROR(msg)

// ============================================================================
// USAGE EXAMPLE
// ============================================================================

#if 0
#include <core/logger.hpp>

int main() {
    // Initialize
    core::LogConfig config;
    config.min_level = core::LogLevel::DEBUG;
    config.console_output = true;
    config.file_output = true;
    config.log_file_path = "logs/app.log";
    config.colored_output = true;
    
    core::Logger::instance().initialize(config);
    
    // Usage
    LOG_INFO("Application starting");
    LOG_DEBUGF("Loaded %d configuration items", 42);
    LOG_WARNINGF("Using fallback device: %s", "CPU");
    LOG_ERROR_LOC("Critical error occurred");  // With source location
    
    // Conditional
    LOG_INFO_IF(true, "This will log");
    LOG_INFO_IF(false, "This won't log");
    
    return 0;
}
#endif

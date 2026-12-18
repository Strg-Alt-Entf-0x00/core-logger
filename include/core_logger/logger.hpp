/**
 * @file core_logger/logger.hpp
 * @brief C++20 header-only logging library.
 */

#pragma once

#include <atomic>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <source_location>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// Optional JSON support (requires yyjson)
#ifdef CORE_LOGGER_JSON_SUPPORT
#include <yyjson.h>

#endif

namespace core_logger {

// ============================================================================
// Log Levels
// ============================================================================

enum class LogLevel {
  Trace = 0,
  Debug = 1,
  Info = 2,
  Warning = 3,
  Error = 4,
  Critical = 5,
  Off = 6
};

// ============================================================================
// Logger Configuration
// ============================================================================

struct LogConfig {
  LogLevel min_level = LogLevel::Info;
  bool console_output = true;
  bool file_output = false;
  std::filesystem::path log_file_path;
  bool colored_output = true;
  bool json_format = false;

  // Rotation settings
  size_t max_file_size_bytes = 10 * 1024 * 1024; // 10 MB
  size_t max_files = 3;
};

// ============================================================================
// Source Location (C++20 std::source_location - Native!)
// ============================================================================

// C++20: Native source location tracking
using SourceLoc = std::source_location;

template <typename T>
concept LoggableType = requires(T value) {
  { std::format("{}", value) } -> std::convertible_to<std::string>;
} || std::is_convertible_v<T, std::string_view>;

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
    if (config.file_output) {
      if (config.log_file_path.empty()) {
        throw std::invalid_argument(
            "log_file_path must be set when file_output is enabled");
      }
      if (config.max_file_size_bytes == 0 || config.max_files == 0) {
        throw std::invalid_argument(
            "file rotation size and max_files must be greater than zero");
      }
    }
    if (config.json_format && !config.file_output) {
      throw std::invalid_argument(
          "json_format requires file_output to be enabled");
    }
#ifndef CORE_LOGGER_JSON_SUPPORT
    if (config.json_format) {
      throw std::invalid_argument(
          "json_format requires CORE_LOGGER_JSON_SUPPORT");
    }
#endif

    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
      file_stream_.flush();
      if (!file_stream_) {
        throw std::ios_base::failure("Failed to flush the current log file");
      }
      file_stream_.close();
      if (file_stream_.fail()) {
        throw std::ios_base::failure("Failed to close the current log file");
      }
    }
    file_stream_.clear();
    config_ = config;
    level_.store(config.min_level, std::memory_order_relaxed);
    current_file_size_ = 0;

    if (config_.file_output) {
      open_log_file();
    }
  }

  // ========================================================================
  // Level Control
  // ========================================================================

  void set_level(LogLevel new_level) {
    level_.store(new_level, std::memory_order_relaxed);
  }

  LogLevel get_level() const { return level_.load(std::memory_order_relaxed); }

  // Fast level check used by logging macros
  inline bool should_log(LogLevel log_level) const {
    return log_level != LogLevel::Off &&
           log_level >= level_.load(std::memory_order_relaxed);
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
    if (config_.file_output) {
      if (!file_stream_.is_open()) {
        throw std::ios_base::failure("The configured log file is not open");
      }
      if (config_.json_format) {
        write_json(log_level, log_message, loc);
      } else {
        file_stream_ << formatted << std::endl;
        if (!file_stream_) {
          throw std::ios_base::failure("Failed to write to the log file");
        }
        update_file_size_and_rotate();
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
    if (!format) {
      throw std::invalid_argument("format must not be null");
    }

    const std::string message = format_message(format, std::forward<Args>(args)...);
    log(log_level, message);
  }

  template <typename... Args>
  void logf(SourceLoc loc, LogLevel log_level, const char *format, Args &&...args) {
    if (!should_log(log_level))
      return;
    if (!format) {
      throw std::invalid_argument("format must not be null");
    }

    const std::string message = format_message(format, std::forward<Args>(args)...);
    log(loc, log_level, message);
  }

  // ========================================================================
  // Convenience Methods (per level)
  // ========================================================================

  void trace(std::string_view msg) { log(LogLevel::Trace, msg); }
  void debug(std::string_view msg) { log(LogLevel::Debug, msg); }
  void info(std::string_view msg) { log(LogLevel::Info, msg); }
  void warning(std::string_view msg) { log(LogLevel::Warning, msg); }
  void error(std::string_view msg) { log(LogLevel::Error, msg); }
  void critical(std::string_view msg) { log(LogLevel::Critical, msg); }

  // With source location
  void trace(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Trace, msg);
  }
  void debug(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Debug, msg);
  }
  void info(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Info, msg);
  }
  void warning(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Warning, msg);
  }
  void error(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Error, msg);
  }
  void critical(SourceLoc loc, std::string_view msg) {
    log(loc, LogLevel::Critical, msg);
  }

  // Printf-style convenience
  template <typename... Args> void tracef(const char *fmt, Args &&...args) {
    logf(LogLevel::Trace, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void debugf(const char *fmt, Args &&...args) {
    logf(LogLevel::Debug, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void infof(const char *fmt, Args &&...args) {
    logf(LogLevel::Info, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void warningf(const char *fmt, Args &&...args) {
    logf(LogLevel::Warning, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void errorf(const char *fmt, Args &&...args) {
    logf(LogLevel::Error, fmt, std::forward<Args>(args)...);
  }

  template <typename... Args> void criticalf(const char *fmt, Args &&...args) {
    logf(LogLevel::Critical, fmt, std::forward<Args>(args)...);
  }

  // ========================================================================
  // File Management
  // ========================================================================

  void flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
      file_stream_.flush();
      if (!file_stream_) {
        throw std::ios_base::failure("Failed to flush the log file");
      }
    }
  }

  void close() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (file_stream_.is_open()) {
      file_stream_.flush();
      if (!file_stream_) {
        throw std::ios_base::failure("Failed to flush the log file");
      }
      file_stream_.close();
      if (file_stream_.fail()) {
        throw std::ios_base::failure("Failed to close the log file");
      }
    }
    file_stream_.clear();
  }

private:
  Logger() = default;
  ~Logger() = default;

  template <typename... Args>
  static std::string format_message(const char *format, Args &&...args) {
    const int required =
        std::snprintf(nullptr, 0, format, std::forward<Args>(args)...);
    if (required < 0) {
      throw std::runtime_error("Failed to format the log message");
    }

    std::string message(static_cast<size_t>(required) + 1, '\0');
    const int written = std::snprintf(
        message.data(), message.size(), format, std::forward<Args>(args)...);
    if (written < 0 || written != required) {
      throw std::runtime_error("Failed to format the log message");
    }
    message.resize(static_cast<size_t>(written));
    return message;
  }

  std::mutex mutex_;
  std::atomic<LogLevel> level_{LogLevel::Info};
  LogConfig config_;
  std::ofstream file_stream_;
  std::uintmax_t current_file_size_ = 0;

  // ========================================================================
  // Helper Methods
  // ========================================================================

  void open_log_file() {
    if (config_.log_file_path.has_parent_path()) {
      std::filesystem::create_directories(config_.log_file_path.parent_path());
    }

    file_stream_.open(config_.log_file_path, std::ios::out | std::ios::app);
    if (!file_stream_.is_open()) {
      throw std::ios_base::failure("Failed to open log file: " +
                                   config_.log_file_path.string());
    }

    std::error_code error;
    current_file_size_ = std::filesystem::file_size(config_.log_file_path, error);
    if (error) {
      file_stream_.close();
      file_stream_.clear();
      throw std::filesystem::filesystem_error(
          "Failed to get the log file size", config_.log_file_path, error);
    }
  }

  void check_rotation() {
    if (current_file_size_ >= config_.max_file_size_bytes) {
      rotate_files();
    }
  }

  void rotate_files() {
    file_stream_.flush();
    if (!file_stream_) {
      throw std::ios_base::failure("Failed to flush the log file before rotation");
    }
    file_stream_.close();
    if (file_stream_.fail()) {
      throw std::ios_base::failure("Failed to close the log file before rotation");
    }
    file_stream_.clear();

    auto base_path = config_.log_file_path;
    const auto rotated_path = [&base_path](size_t index) {
      auto path = base_path;
      path += "." + std::to_string(index);
      return path;
    };

    std::filesystem::remove(rotated_path(config_.max_files));

    for (size_t i = config_.max_files - 1; i > 0; --i) {
      auto from = rotated_path(i);
      auto to = rotated_path(i + 1);
      if (std::filesystem::exists(from)) {
        std::filesystem::rename(from, to);
      }
    }

    if (std::filesystem::exists(base_path)) {
      std::filesystem::rename(base_path, rotated_path(1));
    }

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
    case LogLevel::Trace:
      return "TRACE";
    case LogLevel::Debug:
      return "DEBUG";
    case LogLevel::Info:
      return "INFO";
    case LogLevel::Warning:
      return "WARN";
    case LogLevel::Error:
      return "ERROR";
    case LogLevel::Critical:
      return "CRITICAL";
    default:
      return "UNKNOWN";
    }
  }

  const char *level_to_color(LogLevel level) const {
    if (!config_.colored_output)
      return "";

    switch (level) {
    case LogLevel::Trace:
      return "\033[37m"; // White
    case LogLevel::Debug:
      return "\033[36m"; // Cyan
    case LogLevel::Info:
      return "\033[32m"; // Green
    case LogLevel::Warning:
      return "\033[33m"; // Yellow
    case LogLevel::Error:
      return "\033[31m"; // Red
    case LogLevel::Critical:
      return "\033[35m"; // Magenta
    default:
      return "";
    }
  }

  void write_to_console(LogLevel log_level, const std::string &formatted) {
    const char *color = level_to_color(log_level);
    const char *reset = config_.colored_output ? "\033[0m" : "";

    if (log_level >= LogLevel::Error) {
      std::cerr << color << formatted << reset << std::endl;
    } else {
      std::cout << color << formatted << reset << std::endl;
    }
  }

#ifdef CORE_LOGGER_JSON_SUPPORT
  void write_json(LogLevel log_level, std::string_view log_message, SourceLoc loc) {
    std::unique_ptr<yyjson_mut_doc, decltype(&yyjson_mut_doc_free)> doc(
        yyjson_mut_doc_new(nullptr), &yyjson_mut_doc_free);
    if (!doc) {
      throw std::bad_alloc();
    }

    yyjson_mut_val *root = yyjson_mut_obj(doc.get());
    if (!root) {
      throw std::bad_alloc();
    }
    yyjson_mut_doc_set_root(doc.get(), root);

    const std::string timestamp = get_timestamp();
    if (!yyjson_mut_obj_add_strcpy(doc.get(), root, "timestamp",
                                   timestamp.c_str()) ||
        !yyjson_mut_obj_add_strcpy(doc.get(), root, "level",
                                   level_to_string(log_level)) ||
        !yyjson_mut_obj_add_strncpy(
            doc.get(), root, "message",
            log_message.empty() ? "" : log_message.data(), log_message.size())) {
      throw std::bad_alloc();
    }

    const char *filename = loc.file_name();
    if (filename && filename[0] != '\0') {
      yyjson_mut_val *loc_obj = yyjson_mut_obj_add_obj(doc.get(), root, "source");
      if (!loc_obj ||
          !yyjson_mut_obj_add_strcpy(doc.get(), loc_obj, "file", filename) ||
          !yyjson_mut_obj_add_int(doc.get(), loc_obj, "line",
                                  static_cast<int>(loc.line())) ||
          !yyjson_mut_obj_add_strcpy(doc.get(), loc_obj, "function",
                                     loc.function_name())) {
        throw std::bad_alloc();
      }
    }

    std::unique_ptr<char, decltype(&std::free)> json(
        yyjson_mut_write(doc.get(), 0, nullptr), &std::free);
    if (!json) {
      throw std::runtime_error("Failed to serialize the JSON log entry");
    }

    file_stream_ << json.get() << std::endl;
    if (!file_stream_) {
      throw std::ios_base::failure("Failed to write JSON to the log file");
    }
    update_file_size_and_rotate();
  }
#else
  void write_json(LogLevel, std::string_view, SourceLoc) {
    throw std::logic_error("JSON output support is not enabled");
  }
#endif

  void update_file_size_and_rotate() {
    const auto position = file_stream_.tellp();
    if (position == std::streampos(-1)) {
      throw std::ios_base::failure("Failed to determine the log file size");
    }
    current_file_size_ =
        static_cast<std::uintmax_t>(static_cast<std::streamoff>(position));
    check_rotation();
  }
};

// ============================================================================
// Global Convenience Functions
// ============================================================================

inline Logger &get_logger() { return Logger::instance(); }

inline bool should_log(LogLevel log_level) {
  return Logger::instance().should_log(log_level);
}

} // namespace core_logger

#define CORE_LOGGER_DETAIL_SOURCE_LOCATION() ::core_logger::SourceLoc::current()
#define CORE_LOGGER_DETAIL_LOG(log_level, ...)                                     \
  do {                                                                             \
    if (::core_logger::should_log(log_level)) {                                    \
      __VA_ARGS__;                                                                 \
    }                                                                              \
  } while (false)

#define CORE_LOGGER_TRACE(msg)                                                     \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Trace,                           \
                         ::core_logger::Logger::instance().trace(msg))
#define CORE_LOGGER_DEBUG(msg)                                                     \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Debug,                           \
                         ::core_logger::Logger::instance().debug(msg))
#define CORE_LOGGER_INFO(msg)                                                      \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Info,                            \
                         ::core_logger::Logger::instance().info(msg))
#define CORE_LOGGER_WARNING(msg)                                                   \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Warning,                         \
                         ::core_logger::Logger::instance().warning(msg))
#define CORE_LOGGER_ERROR(msg)                                                     \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Error,                           \
                         ::core_logger::Logger::instance().error(msg))
#define CORE_LOGGER_CRITICAL(msg)                                                  \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Critical,                        \
                         ::core_logger::Logger::instance().critical(msg))

#define CORE_LOGGER_TRACEF(...)                                                    \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Trace,                           \
                         ::core_logger::Logger::instance().tracef(__VA_ARGS__))
#define CORE_LOGGER_DEBUGF(...)                                                    \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Debug,                           \
                         ::core_logger::Logger::instance().debugf(__VA_ARGS__))
#define CORE_LOGGER_INFOF(...)                                                     \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Info,                            \
                         ::core_logger::Logger::instance().infof(__VA_ARGS__))
#define CORE_LOGGER_WARNINGF(...)                                                  \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Warning,                         \
                         ::core_logger::Logger::instance().warningf(__VA_ARGS__))
#define CORE_LOGGER_ERRORF(...)                                                    \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Error,                           \
                         ::core_logger::Logger::instance().errorf(__VA_ARGS__))
#define CORE_LOGGER_CRITICALF(...)                                                 \
  CORE_LOGGER_DETAIL_LOG(::core_logger::LogLevel::Critical,                        \
                         ::core_logger::Logger::instance().criticalf(__VA_ARGS__))

#define CORE_LOGGER_TRACE_LOC(msg)                                                 \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Trace,                                              \
      ::core_logger::Logger::instance().trace(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                               msg))
#define CORE_LOGGER_DEBUG_LOC(msg)                                                 \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Debug,                                              \
      ::core_logger::Logger::instance().debug(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                               msg))
#define CORE_LOGGER_INFO_LOC(msg)                                                  \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Info,                                               \
      ::core_logger::Logger::instance().info(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                              msg))
#define CORE_LOGGER_WARNING_LOC(msg)                                               \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Warning,                                            \
      ::core_logger::Logger::instance().warning(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                                 msg))
#define CORE_LOGGER_ERROR_LOC(msg)                                                 \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Error,                                              \
      ::core_logger::Logger::instance().error(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                               msg))
#define CORE_LOGGER_CRITICAL_LOC(msg)                                              \
  CORE_LOGGER_DETAIL_LOG(                                                          \
      ::core_logger::LogLevel::Critical,                                           \
      ::core_logger::Logger::instance().critical(CORE_LOGGER_DETAIL_SOURCE_LOCATION(), \
                                                  msg))

#define CORE_LOGGER_INFO_IF(condition, msg)                                        \
  do {                                                                             \
    if (condition) {                                                               \
      CORE_LOGGER_INFO(msg);                                                       \
    }                                                                              \
  } while (false)
#define CORE_LOGGER_ERROR_IF(condition, msg)                                       \
  do {                                                                             \
    if (condition) {                                                               \
      CORE_LOGGER_ERROR(msg);                                                      \
    }                                                                              \
  } while (false)

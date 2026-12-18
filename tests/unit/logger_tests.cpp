#include <core_logger/logger.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

class TemporaryDirectory {
public:
  TemporaryDirectory() {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    path_ = std::filesystem::temp_directory_path() /
            ("core_logger_tests_" + std::to_string(suffix));
    std::filesystem::create_directories(path_);
  }

  ~TemporaryDirectory() {
    std::error_code error;
    std::filesystem::remove_all(path_, error);
  }

  const std::filesystem::path &path() const { return path_; }

private:
  std::filesystem::path path_;
};

void require(bool condition, const char *message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

std::string read_file(const std::filesystem::path &path) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    throw std::runtime_error("Failed to open test log file");
  }
  return std::string(std::istreambuf_iterator<char>(input),
                     std::istreambuf_iterator<char>());
}

void test_configuration_validation() {
  auto &logger = core_logger::Logger::instance();
  core_logger::LogConfig config;
  config.file_output = true;

  bool missing_path_rejected = false;
  try {
    logger.initialize(config);
  } catch (const std::invalid_argument &) {
    missing_path_rejected = true;
  }
  require(missing_path_rejected, "File output without a path was accepted");

  config.log_file_path = "unused.log";
  config.max_files = 0;
  bool invalid_rotation_rejected = false;
  try {
    logger.initialize(config);
  } catch (const std::invalid_argument &) {
    invalid_rotation_rejected = true;
  }
  require(invalid_rotation_rejected, "Invalid rotation settings were accepted");

#ifndef CORE_LOGGER_JSON_SUPPORT
  config = {};
  config.file_output = true;
  config.log_file_path = "unused.log";
  config.json_format = true;
  bool unsupported_json_rejected = false;
  try {
    logger.initialize(config);
  } catch (const std::invalid_argument &) {
    unsupported_json_rejected = true;
  }
  require(unsupported_json_rejected,
          "JSON output was accepted without JSON support");
#endif
}

void test_filtering_and_long_messages() {
  TemporaryDirectory directory;
  auto &logger = core_logger::Logger::instance();
  core_logger::LogConfig config;
  config.min_level = core_logger::LogLevel::Warning;
  config.console_output = false;
  config.file_output = true;
  config.log_file_path = directory.path() / "filter.log";
  logger.initialize(config);

  int evaluations = 0;
  CORE_LOGGER_INFOF("%d", ++evaluations);
  require(evaluations == 0, "Filtered log arguments were evaluated");

  CORE_LOGGER_WARNINGF("%d", ++evaluations);
  require(evaluations == 1, "Enabled log arguments were not evaluated");
  logger.log(core_logger::LogLevel::Off, "disabled entry");

  const std::string long_message(2048, 'x');
  logger.warningf("%s", long_message.c_str());
  logger.close();

  const std::string output = read_file(config.log_file_path);
  require(output.find("disabled entry") == std::string::npos,
          "The Off log level was written as a regular message");
  require(output.find(long_message) != std::string::npos,
          "Long formatted log message was truncated");
}

void test_file_open_failure() {
  TemporaryDirectory directory;
  const auto blocker_path = directory.path() / "not_a_directory";
  {
    std::ofstream blocker(blocker_path);
    require(static_cast<bool>(blocker), "Failed to create the file-open fixture");
  }

  core_logger::LogConfig config;
  config.console_output = false;
  config.file_output = true;
  config.log_file_path = blocker_path / "app.log";

  bool failure_reported = false;
  try {
    core_logger::Logger::instance().initialize(config);
  } catch (const std::filesystem::filesystem_error &) {
    failure_reported = true;
  }
  require(failure_reported, "Log file creation failure was not reported");

  core_logger::LogConfig reset_config;
  reset_config.console_output = false;
  core_logger::Logger::instance().initialize(reset_config);
}

void test_file_output_and_reinitialization() {
  TemporaryDirectory directory;
  auto &logger = core_logger::Logger::instance();

  core_logger::LogConfig first_config;
  first_config.console_output = false;
  first_config.file_output = true;
  first_config.log_file_path = directory.path() / "first" / "app.log";
  logger.initialize(first_config);
  CORE_LOGGER_INFO_LOC("first entry");
  logger.flush();

  core_logger::LogConfig second_config = first_config;
  second_config.log_file_path = directory.path() / "second" / "app.log";
  logger.initialize(second_config);
  logger.info("second entry");
  logger.flush();
  logger.close();

  const std::string first_log = read_file(first_config.log_file_path);
  const std::string second_log = read_file(second_config.log_file_path);
  require(first_log.find("first entry") != std::string::npos,
          "First configured log file did not receive its entry");
  require(first_log.find("second entry") == std::string::npos,
          "Reinitialization continued writing to the previous log file");
  require(second_log.find("second entry") != std::string::npos,
          "Reinitialized log file did not receive its entry");
  require(first_log.find("logger_tests.cpp:") != std::string::npos,
          "Source-location macro did not record its call site");
}

void test_file_rotation() {
  TemporaryDirectory directory;
  auto &logger = core_logger::Logger::instance();

  core_logger::LogConfig config;
  config.console_output = false;
  config.file_output = true;
  config.log_file_path = directory.path() / "rotation.log";
  config.max_file_size_bytes = 1;
  config.max_files = 2;
  logger.initialize(config);

  logger.info("entry one");
  logger.info("entry two");
  logger.info("entry three");
  logger.close();

  require(std::filesystem::exists(directory.path() / "rotation.log.1"),
          "First rotated log file was not created");
  require(std::filesystem::exists(directory.path() / "rotation.log.2"),
          "Rotation did not retain the configured number of files");
}

#ifdef CORE_LOGGER_JSON_SUPPORT
void test_json_output() {
  TemporaryDirectory directory;
  auto &logger = core_logger::Logger::instance();

  core_logger::LogConfig config;
  config.console_output = false;
  config.file_output = true;
  config.json_format = true;
  config.log_file_path = directory.path() / "app.jsonl";
  logger.initialize(config);
  logger.info("json entry");
  logger.close();

  const std::string output = read_file(config.log_file_path);
  require(output.find("\"level\":\"INFO\"") != std::string::npos,
          "JSON log entry did not include its level");
  require(output.find("\"message\":\"json entry\"") != std::string::npos,
          "JSON log entry did not include its message");
}
#endif

} // namespace

int main() {
  struct TestCase {
    const char *name;
    void (*run)();
  };

  const TestCase tests[] = {
      {"configuration validation", test_configuration_validation},
      {"filtering and long messages", test_filtering_and_long_messages},
      {"file open failure", test_file_open_failure},
      {"file output and reinitialization", test_file_output_and_reinitialization},
      {"file rotation", test_file_rotation},
#ifdef CORE_LOGGER_JSON_SUPPORT
      {"JSON output", test_json_output},
#endif
  };

  for (const auto &test : tests) {
    try {
      test.run();
      std::cout << "[PASS] " << test.name << '\n';
    } catch (const std::exception &error) {
      std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
      return 1;
    }
  }

  return 0;
}

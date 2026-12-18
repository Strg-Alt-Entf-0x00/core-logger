#include <core_logger/logger.hpp>

int main() {
  core_logger::LogConfig config;
  config.console_output = false;
  core_logger::Logger::instance().initialize(config);
  CORE_LOGGER_INFO("Installed package consumer test");
  return 0;
}

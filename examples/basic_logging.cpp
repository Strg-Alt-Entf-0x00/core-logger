// ==============================================================================
// basic_logging.cpp - Core Logger Example (Clean API)
// ==============================================================================

#include <core_logger/logger.hpp>
int main() {
    core_logger::LogConfig config;
    config.min_level = core_logger::LogLevel::Info;
    config.console_output = true;
    config.colored_output = true;
    core_logger::Logger::instance().initialize(config);

    CORE_LOGGER_INFO("Application started");
    CORE_LOGGER_INFOF("Configuration loaded: %d items", 42);
    CORE_LOGGER_DEBUGF("Debug value: %s", "example");
    CORE_LOGGER_WARNING("Example warning message");
    CORE_LOGGER_ERROR("Example error message");

    bool verbose = true;
    CORE_LOGGER_INFO_IF(verbose, "Verbose mode enabled");
    CORE_LOGGER_INFO_LOC("Checkpoint reached");

    CORE_LOGGER_INFO("Application finished");
    return 0;
}

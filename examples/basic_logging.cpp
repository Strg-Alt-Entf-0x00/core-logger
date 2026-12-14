// ==============================================================================
// basic_logging.cpp - Core Logger Example (Clean API)
// ==============================================================================

#include <core_logger/logger.hpp>
#include <thread>
#include <chrono>

int main() {
    // Initialize logger (once at startup)
    core_logger::LogConfig config;
    config.min_level = core_logger::LogLevel::Info;
    config.console_output = true;
    config.colored_output = true;
    core_logger::Logger::instance().initialize(config);
    
    // Basic logging
    CORE_LOGGER_INFO("Application started");
    
    // Printf-style formatting (most common)
    CORE_LOGGER_INFOF("Configuration loaded: %d items", 42);
    CORE_LOGGER_DEBUGF("Debug value: %s", "test_value");
    
    // Different levels
    CORE_LOGGER_WARNING("This is a warning message");
    CORE_LOGGER_ERROR("Error occurred during processing");
    CORE_LOGGER_CRITICAL("Critical system failure!");
    
    // Simulate some work
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Conditional logging
    bool verbose = true;
    CORE_LOGGER_INFO_IF(verbose, "Verbose mode enabled");
    
    // With source location (debugging)
    CORE_LOGGER_INFO_LOC("Checkpoint reached");
    
    CORE_LOGGER_INFO("Application finished");
    
    return 0;
}

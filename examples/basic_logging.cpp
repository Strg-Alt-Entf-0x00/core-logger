// ==============================================================================
// basic_logging.cpp - Core Logger Example (Clean API)
// ==============================================================================

#include <core/logger.hpp>
#include <thread>
#include <chrono>

int main() {
    // Initialize logger (once at startup)
    core::LogConfig config;
    config.min_level = core::LogLevel::INFO;
    config.console_output = true;
    config.colored_output = true;
    core::Logger::instance().initialize(config);
    
    // Basic logging
    LOG_INFO("Application started");
    
    // Printf-style formatting (most common)
    LOG_INFOF("Configuration loaded: %d items", 42);
    LOG_DEBUGF("Debug value: %s", "test_value");
    
    // Different levels
    LOG_WARNING("This is a warning message");
    LOG_ERROR("Error occurred during processing");
    LOG_CRITICAL("Critical system failure!");
    
    // Simulate some work
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    // Conditional logging
    bool verbose = true;
    LOG_INFO_IF(verbose, "Verbose mode enabled");
    
    // With source location (debugging)
    LOG_INFO_LOC("Checkpoint reached");
    
    LOG_INFO("Application finished");
    
    return 0;
}

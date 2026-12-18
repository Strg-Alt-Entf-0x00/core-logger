cmake_minimum_required(VERSION 3.20)
project(core_logger_package_consumer LANGUAGES CXX)

find_package(core-logger CONFIG REQUIRED)

add_executable(core_logger_package_consumer main.cpp)
target_link_libraries(core_logger_package_consumer
    PRIVATE core_logger::core_logger
)

enable_testing()
add_test(NAME core_logger.installed_package COMMAND core_logger_package_consumer)

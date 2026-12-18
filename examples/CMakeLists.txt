# Logger Examples

add_executable(basic_logging basic_logging.cpp)
target_link_libraries(basic_logging PRIVATE core_logger::core_logger)

if(MSVC)
    target_compile_options(basic_logging PRIVATE /W4 /WX /utf-8)
else()
    target_compile_options(basic_logging PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

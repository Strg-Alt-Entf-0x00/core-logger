add_executable(core_logger_unit_tests logger_tests.cpp)
target_link_libraries(core_logger_unit_tests PRIVATE core_logger::core_logger)

if(MSVC)
    target_compile_options(core_logger_unit_tests PRIVATE /W4 /WX /utf-8)
else()
    target_compile_options(core_logger_unit_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_test(NAME core_logger.unit COMMAND core_logger_unit_tests)

cmake_minimum_required(VERSION 3.16)
project(enigma-simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(enigma main.cpp)

if(MSVC)
    target_compile_options(enigma PRIVATE /W4)
else()
    target_compile_options(enigma PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

# Each test feeds tests/<name>.in to the program and compares its output
# with tests/<name>.expected.
foreach(test_name
        enigma_i_aaaaa
        enigma_i_helloworld
        enigma_i_double_step
        multiple_tasks)
    add_test(
        NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
            -DEXECUTABLE=$<TARGET_FILE:enigma>
            -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/tests/${test_name}.in
            -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/tests/${test_name}.expected
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/run_test.cmake)
endforeach()

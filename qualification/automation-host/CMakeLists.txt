cmake_minimum_required(VERSION 3.20)
project(luma_automation_host_qualification LANGUAGES CXX)
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
    message(FATAL_ERROR "Linux GCC/Clang host-only qualification")
endif()
add_executable(daily_wall_observation_test daily_wall_observation_test.cpp)
set_target_properties(daily_wall_observation_test PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
target_compile_options(daily_wall_observation_test PRIVATE
    -Os -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Werror
    -fno-exceptions -fno-rtti -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
target_link_options(daily_wall_observation_test PRIVATE -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie)
enable_testing()
add_test(NAME daily_wall_observation_fixture COMMAND daily_wall_observation_test)
set_tests_properties(daily_wall_observation_fixture PROPERTIES TIMEOUT 30)

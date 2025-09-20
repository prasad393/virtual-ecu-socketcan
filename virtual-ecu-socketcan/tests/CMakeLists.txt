cmake_minimum_required(VERSION 3.16)
project(virtual_ecu_tests CXX)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(test_uds test_uds.cpp)
target_link_libraries(test_uds PRIVATE gtest gtest_main)
add_test(NAME test_uds COMMAND test_uds)

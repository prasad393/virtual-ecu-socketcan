cmake_minimum_required(VERSION 3.16)
project(virtual_ecu_socketcan CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(uds_server uds_server.cpp)
add_executable(uds_client uds_client.cpp)
add_executable(can_publisher can_publisher.cpp)

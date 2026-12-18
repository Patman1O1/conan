cmake_minimum_required(VERSION 3.15)
project(test_package LANGUAGES CXX)

find_package(forward_list REQUIRED CONFIG)

add_executable(${PROJECT_NAME} test_package.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE collections::forward_list)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_26)

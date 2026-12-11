cmake_minimum_required(VERSION 3.15)
project(test_package LANGUAGES CXX)

find_package(circular_inplace_vector REQUIRED CONFIG)

add_executable(${PROJECT_NAME} test_package.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE collections::circular_inplace_vector)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_26)

cmake_minimum_required(VERSION 3.15)
project(test_package LANGUAGES C)

find_package(c_containers REQUIRED CONFIG)

add_executable(${PROJECT_NAME} test_package.c)
target_link_libraries(${PROJECT_NAME} PRIVATE c_containers::c_containers)
target_compile_features(${PROJECT_NAME} PRIVATE c_std_23)

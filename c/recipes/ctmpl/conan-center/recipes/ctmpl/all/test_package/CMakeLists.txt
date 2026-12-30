cmake_minimum_required(VERSION 3.15)
project(test_package LANGUAGES C)

find_package(ctmpl REQUIRED CONFIG)

add_executable(${PROJECT_NAME} test_package.c)
target_link_libraries(${PROJECT_NAME} PRIVATE ctmpl::ctmpl)
target_compile_features(${PROJECT_NAME} PRIVATE c_std_23)

cmake_minimum_required(VERSION 3.22.1)
project(hello_world LANGUAGES CXX)

add_library(hello_world SHARED src/main/cpp/main.cpp)

find_library(android-lib android)
find_library(log-lib log)

target_link_libraries(hello_world ${android-lib} ${log-lib})

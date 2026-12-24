cmake_minimum_required(VERSION 3.20)

project(SUMY_LIFE VERSION 0.1.0 DESCRIPTION "Open-world life simulator set in Sumy, Ukraine" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(sumy_life
    src/main.cpp
    engine/application.cpp
)

target_include_directories(sumy_life PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(sumy_life PRIVATE /W4 /permissive-)
else()
    target_compile_options(sumy_life PRIVATE -Wall -Wextra -Wpedantic)
endif()

message(STATUS "Configuring SUMY-LIFE ${PROJECT_VERSION}")
message(STATUS "C++ standard: C++20")

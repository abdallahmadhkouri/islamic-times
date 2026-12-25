cmake_minimum_required(VERSION 3.21)
project(islamic-times VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(ISLAMIC_TIMES_BUILD_TESTS "Build the unit tests" ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network)

add_subdirectory(src)

option(ISLAMIC_TIMES_BUILD_TOOLS "Build the probe tool" ON)

if(ISLAMIC_TIMES_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(ISLAMIC_TIMES_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

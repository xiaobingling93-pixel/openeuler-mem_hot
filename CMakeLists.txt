cmake_minimum_required(VERSION 3.16)
project(MemoryHeatAnalysis LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -g)

include_directories(include)
include_directories(/usr/include /usr/local/include)

find_package(Threads REQUIRED)

find_library(KPERF_LIB kperf
    HINTS /usr/lib /usr/local/lib
    DOC "libkperf library"
)

if(NOT KPERF_LIB)
    message(FATAL_ERROR "libkperf not found!")
endif()

add_executable(mem_hot
    src/main.cpp
)

target_link_libraries(mem_hot PRIVATE Threads::Threads ${KPERF_LIB})

set_target_properties(mem_hot PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/src
)
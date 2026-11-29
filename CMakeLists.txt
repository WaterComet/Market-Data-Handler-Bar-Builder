cmake_minimum_required(VERSION 3.16)
project(market_data_bar_builder CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Core library (parser + data model)
add_library(mdb_core
    src/parser.cpp
    src/bar_builder.cpp
)
target_include_directories(mdb_core PUBLIC include)
target_compile_options(mdb_core PRIVATE -Wall -Wextra -Werror)

# Ingestion executable
add_executable(mdb_ingest src/main.cpp)
target_link_libraries(mdb_ingest PRIVATE mdb_core)

# Tests
enable_testing()
add_subdirectory(tests)


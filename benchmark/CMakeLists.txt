# Copyright 2026 Nigel Stewart
# Distributed under the Boost Software License, Version 1.0.
# https://www.boost.org/LICENSE_1_0.txt

# Benchmarks for Boost.CircularBuffer, using Google Benchmark.
# This is a separate project, not part of the library build:
#
#   cmake -S benchmark -B build-benchmark -G Ninja -DCMAKE_BUILD_TYPE=Release
#   ninja -C build-benchmark
#   build-benchmark/boost_circular_buffer_benchmark

cmake_minimum_required(VERSION 3.10...3.31)

project(boost_circular_buffer_benchmark LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(benchmark REQUIRED)
find_package(Boost 1.85 CONFIG REQUIRED)

add_executable(boost_circular_buffer_benchmark benchmark.cpp)

# This repository's headers come first, so that they shadow those of the installed Boost.
target_include_directories(boost_circular_buffer_benchmark BEFORE PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_link_libraries(boost_circular_buffer_benchmark PRIVATE Boost::headers benchmark::benchmark_main)
target_compile_features(boost_circular_buffer_benchmark PRIVATE cxx_std_17)

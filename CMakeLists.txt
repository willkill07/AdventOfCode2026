cmake_minimum_required(VERSION 4.0)

project(AdventOfCode2026 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED On)
set(CMAKE_CXX_EXTENSIONS Off)

add_library(aoc_options INTERFACE)
target_compile_features(aoc_options INTERFACE cxx_std_26)
target_compile_options(aoc_options INTERFACE "--embed-dir=${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(aoc_options INTERFACE
    -Wall
    -Wextra
    -Wconversion
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:
        -Wno-c23-extensions
        -stdlib=libc++
        -fconstexpr-steps=2000000000
    >
    $<$<CXX_COMPILER_ID:GNU>:
        -fconstexpr-ops-limit=2000000000
    >
)
target_link_libraries(aoc_options INTERFACE
    $<$<CXX_COMPILER_ID:Clang,AppleClang>:
        -stdlib=libc++
    >
)

file(GLOB AOC_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

foreach(src IN LISTS AOC_SOURCES)
    get_filename_component(target_name "${src}" NAME_WLE)
    add_executable("${target_name}" "${src}")
    target_link_libraries("${target_name}" PRIVATE aoc_options)

    # Clang's experimental interpreter rejects Day 5's constexpr std::variant visitation.
    if(NOT target_name STREQUAL "day05")
        target_compile_options("${target_name}" PRIVATE
            $<$<CXX_COMPILER_ID:Clang>:-fexperimental-new-constant-interpreter>
        )
    endif()
endforeach()

cmake_minimum_required(VERSION 3.20)
project(QuickSort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(quicksort_benchmark benchmark.cpp)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "Use the shared CRT for Google Test")
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(quicksort_tests tests.cpp)
    target_link_libraries(quicksort_tests PRIVATE GTest::gtest_main)
    include(GoogleTest)
    gtest_discover_tests(quicksort_tests)
endif()

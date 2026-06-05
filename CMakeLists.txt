cmake_minimum_required(VERSION 3.16)
project(UltraNum VERSION 0.1.0 LANGUAGES CXX)

add_library(ultranum INTERFACE)
add_library(UltraNum::ultranum ALIAS ultranum)
target_include_directories(ultranum INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(ultranum INTERFACE cxx_std_17)

option(ULTRANUM_BUILD_TESTS "Build UltraNum tests" ON)
option(ULTRANUM_BUILD_EXAMPLES "Build UltraNum examples" ON)

if(ULTRANUM_BUILD_EXAMPLES)
    add_executable(ultranum_example examples/basic.cpp)
    target_link_libraries(ultranum_example PRIVATE UltraNum::ultranum)
endif()

if(ULTRANUM_BUILD_TESTS)
    enable_testing()
    add_executable(ultranum_tests tests/ultranum_tests.cpp)
    target_link_libraries(ultranum_tests PRIVATE UltraNum::ultranum)
    add_test(NAME ultranum_tests COMMAND ultranum_tests)
endif()

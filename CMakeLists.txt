# C11 模块测试与网页引擎回归测试。
# Created on 2026-12-15
# @author: https://github.com/meizhaole
cmake_minimum_required(VERSION 3.21)
project(HighSpeedRail VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(configure_hsr_target target)
    target_include_directories(${target} PRIVATE
        include src/train src/order src/waitlist
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

option(HSR_BUILD_MEMBER_TESTS "Build the three member test executables" OFF)

include(CTest)

if(BUILD_TESTING)
    find_program(HSR_NODE_EXECUTABLE NAMES node nodejs)
    if(HSR_NODE_EXECUTABLE)
        add_test(NAME test_web COMMAND "${HSR_NODE_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_web.cjs")
        set_tests_properties(test_web PROPERTIES TIMEOUT 15)
    endif()
endif()

if(BUILD_TESTING AND HSR_BUILD_MEMBER_TESTS)
    add_executable(test_train tests/test_train.c src/train/train.c)
    add_executable(test_order tests/test_order.c src/order/order.c tests/mocks/mock_train.c)
    add_executable(test_waitlist
        tests/test_waitlist.c src/waitlist/waitlist.c
        tests/mocks/mock_train.c tests/mocks/mock_order.c
    )

    foreach(test_target IN ITEMS test_train test_order test_waitlist)
        configure_hsr_target(${test_target})
        target_include_directories(${test_target} PRIVATE tests/mocks)
        set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/test-work/${test_target}")
        file(MAKE_DIRECTORY "${test_dir}/data")
        configure_file(data/trains.txt "${test_dir}/data/trains.txt" COPYONLY)
        add_test(NAME ${test_target} COMMAND ${test_target} WORKING_DIRECTORY "${test_dir}")
    endforeach()
endif()

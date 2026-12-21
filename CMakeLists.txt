# C11 正式程序、全组冒烟测试和可选的成员测试。
# Created on 2026-12-15
# @author: https://github.com/meizhaole
cmake_minimum_required(VERSION 3.21)
project(HighSpeedRail VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(configure_hsr_target target)
    target_include_directories(${target} PRIVATE
        include src/train src/order src/waitlist src/ui
    )
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_executable(high_speed_rail
    src/main.c src/train/train.c src/order/order.c src/waitlist/waitlist.c src/ui/ui.c
)
configure_hsr_target(high_speed_rail)

include(CTest)
option(HSR_BUILD_MEMBER_TESTS "Build the three member test executables" OFF)

if(BUILD_TESTING)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/test-work/session-smoke/data")
    configure_file(data/trains.txt test-work/session-smoke/data/trains.txt COPYONLY)
    add_test(NAME smoke COMMAND "${CMAKE_COMMAND}"
        "-DHSR_PROGRAM=$<TARGET_FILE:high_speed_rail>"
        "-DHSR_SMOKE_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-work/session-smoke"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.cmake"
    )
    set_tests_properties(smoke PROPERTIES TIMEOUT 10)
endif()

if(BUILD_TESTING AND HSR_BUILD_MEMBER_TESTS)
    add_executable(test_train tests/test_train.c src/train/train.c)
    add_executable(test_order tests/test_order.c src/order/order.c tests/mocks/mock_train.c)
    add_executable(test_waitlist
        tests/test_waitlist.c src/waitlist/waitlist.c src/ui/ui.c
        tests/mocks/mock_train.c tests/mocks/mock_order.c
    )

    # 只在成员测试中编译单区间演示。正式目标始终链接真实的 A、B 文件。
    add_executable(demo_c tests/demo_c.c src/waitlist/waitlist.c src/ui/ui.c)
    configure_hsr_target(demo_c)
    add_test(NAME test_c_fifo COMMAND "${CMAKE_COMMAND}"
        "-DHSR_PROGRAM=$<TARGET_FILE:demo_c>" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/c_fifo.cmake")

    foreach(test_target IN ITEMS test_train test_order test_waitlist)
        configure_hsr_target(${test_target})
        target_include_directories(${test_target} PRIVATE tests/mocks)
        set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/test-work/${test_target}")
        file(MAKE_DIRECTORY "${test_dir}/data")
        configure_file(data/trains.txt "${test_dir}/data/trains.txt" COPYONLY)
        add_test(NAME ${test_target} COMMAND ${test_target} WORKING_DIRECTORY "${test_dir}")
    endforeach()
endif()

# 在构建目录检查正式程序的菜单、种子文件和备份恢复。
# Created on 2026-12-15
# @author: https://github.com/meizhaole
file(MAKE_DIRECTORY "${HSR_SMOKE_DIR}/data")
set(order_file "${HSR_SMOKE_DIR}/data/orders.txt")
set(wait_file "${HSR_SMOKE_DIR}/data/waitlist.txt")
set(input_file "${HSR_SMOKE_DIR}/menu-input.txt")
file(REMOVE "${order_file}" "${order_file}.bak" "${wait_file}" "${wait_file}.bak")
file(WRITE "${input_file}" "9\r\n1234567890123456789012345678901234567890123456789012345678901234567890\r\n1\r\n0\r\n")

function(run_menu)
    execute_process(
        COMMAND "${HSR_PROGRAM}"
        WORKING_DIRECTORY "${HSR_SMOKE_DIR}"
        INPUT_FILE "${input_file}"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error_output
        RESULT_VARIABLE status
        ENCODING UTF-8
    )
    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "程序退出错误 ${status}: ${error_output}")
    endif()
    foreach(expected IN ITEMS "高铁票务管理系统" "无效选项" "输入过长" "业务功能未实现" "已退出")
        string(FIND "${output}" "${expected}" found)
        if(found EQUAL -1)
            message(FATAL_ERROR "菜单缺少预期文字 ${expected}\n${output}")
        endif()
    endforeach()
endfunction()

function(check_file path expected)
    file(READ "${path}" actual)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "${path} 内容不符\n${actual}")
    endif()
endfunction()

run_menu()
check_file("${order_file}" "ORDERS|1\n")
check_file("${wait_file}" "WAITLIST|1|0\n")

set(order_content "ORDERS|1\nO0000000001|HX101|青岚|星湾|13800000000|1|REFUNDED|-\n")
file(WRITE "${order_file}" "${order_content}")
file(WRITE "${order_file}.bak" "ORDERS|1\n")
file(RENAME "${wait_file}" "${wait_file}.bak")
run_menu()
check_file("${order_file}" "${order_content}")
check_file("${wait_file}" "WAITLIST|1|0\n")
if(EXISTS "${wait_file}.bak")
    message(FATAL_ERROR "候补备份应已恢复为正式文件")
endif()

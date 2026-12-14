# 检查正式程序的菜单骨架和只读样例目录。
# Created on 2026-12-15
# @author: https://github.com/meizhaole
set(train_file "${HSR_SMOKE_DIR}/data/trains.txt")
set(input_file "${HSR_SMOKE_DIR}/menu-input.txt")
file(SHA256 "${train_file}" train_hash_before)
file(WRITE "${input_file}" "9\r\n1234567890123456789012345678901234567890123456789012345678901234567890\r\n1\r\n0\r\n")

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

file(SHA256 "${train_file}" train_hash_after)
file(GLOB data_entries RELATIVE "${HSR_SMOKE_DIR}/data" "${HSR_SMOKE_DIR}/data/*")
if(NOT train_hash_before STREQUAL train_hash_after OR NOT data_entries STREQUAL "trains.txt")
    message(FATAL_ERROR "程序应使用只读车次样例，data 目录应只含 trains.txt")
endif()

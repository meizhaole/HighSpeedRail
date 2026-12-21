# 检查正式菜单、真实查询和只读数据目录；A 未接入时仅验证菜单预览。
# Created on 2026-12-15
# @author: https://github.com/meizhaole
set(train_file "${HSR_SMOKE_DIR}/data/trains.txt")
set(input_file "${HSR_SMOKE_DIR}/menu-input.txt")
file(SHA256 "${train_file}" train_hash_before)
file(WRITE "${input_file}" "9\r\n1234567890123456789012345678901234567890123456789012345678901234567890\r\n1\r\n广州南\r\n长沙南\r\n2\r\n1\r\n0\r\n")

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

set(expectations "高铁票务管理系统" "无效选项" "输入过长" "已退出")
if(output MATCHES "车次模块尚未接入，当前仅可预览菜单")
    list(APPEND expectations "该业务功能未实现")
    message(STATUS "A 尚未提供 train_load，本次只验菜单和只读目录。")
else()
    # 输入顺序：广州南、长沙南、2 张、按出发时刻排序。
    set(previous -1)
    foreach(train IN ITEMS G9606 G6154 G1116 G6020)
        string(FIND "${output}" "${train}" pos)
        if(pos LESS_EQUAL previous)
            message(FATAL_ERROR "缺少车次或发车顺序错误：${train}\n${output}")
        endif()
        set(previous ${pos})
    endforeach()
endif()
foreach(expected IN LISTS expectations)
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

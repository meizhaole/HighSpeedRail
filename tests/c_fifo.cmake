# 同一套操作可以传给 demo_c，也可以在 A、B 就绪后传给正式程序。
execute_process(
    COMMAND "${HSR_PROGRAM}"
    INPUT_FILE "${CMAKE_CURRENT_LIST_DIR}/c_fifo.in"
    OUTPUT_VARIABLE transcript ERROR_VARIABLE errors RESULT_VARIABLE status
    ENCODING UTF-8 TIMEOUT 10
)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "退出错误 ${status}：${errors}\n${transcript}")
endif()
set(rest "${transcript}")
foreach(step IN ITEMS "G9606" "[最早出发]" "G6154" "[用时最短]" "32 张" "订票成功，订单号：1" "订票成功，订单号：2"
        "沿用本次信息" "候补登记成功，候补号：1" "候补登记成功，候补号：2"
        "退票成功，订单号：1" "本轮已转单 0 笔，仍在等待 2 笔" "16 张" "候补号 2"
        "退票成功，订单号：2" "本轮已转单 1 笔，仍在等待 1 笔"
        "订单号 3  [有效]" "32 张  尾号 0003" "候补号 2" "1 张  尾号 0004"
        "累计登记 2 笔，已转单 1 笔，已取消 0 笔，等待中 1 笔" "转单率：50.00%" "已退出")
    string(FIND "${rest}" "${step}" pos)
    if(pos LESS 0)
        message(FATAL_ERROR "未按顺序出现：${step}\n${transcript}")
    endif()
    string(LENGTH "${step}" len)
    math(EXPR pos "${pos} + ${len}")
    string(SUBSTRING "${rest}" ${pos} -1 rest)
endforeach()
message(STATUS "G6154：首次退票 0 笔转单、2 笔等待；再次退票 1 笔转单、1 笔等待。")

# 可选回放只摘录实际输出，避免重复显示十几次主菜单。
if(HSR_REPLAY)
    string(REGEX MATCHALL "(订票成功，订单号：|候补登记成功，候补号：|退票成功，订单号：|候补处理：|队首余票不足|订单号 3  |候补号 2  |G6154 +17:25|G9606 +14:23|G6154 +16:35|本次候补：|转单率：)[^\r\n]*" lines "${transcript}")
    message("   第 1 笔候补：订票缺票后选择 1，直接沿用本次信息。")
    foreach(line IN LISTS lines)
        message("   ${line}")
    endforeach()
endif()

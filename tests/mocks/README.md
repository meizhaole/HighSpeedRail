# 依赖替身

`mock_train.c` 导出 `train.h` 的全部函数，供 B 和 C 的测试链接。`mock_order.c` 导出 `order.h` 的全部函数，供 C 的测试链接。每个用例先调用相应的 `mock_*_reset()`，再设置需要的返回值和输出。替身只模拟传入有效参数时的调用结果，返回成功也不会修改库存或写文件。

用 `mock_train.reserve_calls` 和 `last_reserve_trip` 等字段检查 B 对 A 的调用。用 `mock_train.reserve_script` 为订单回放设定连续扣票结果，用 `mock_order.book_script` 为一次候补扫描设定连续订票结果。每次用例从脚本第一项开始，脚本耗尽后使用对应的固定状态。脚本数组由测试保留到调用结束。已有用法见 [B 的测试](../test_order.c) 和 [C 的测试](../test_waitlist.c)。

正式程序只链接 `src/`。独立目标为替换的模块只链接这里对应的实现文件。

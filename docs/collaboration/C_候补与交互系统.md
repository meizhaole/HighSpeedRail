# C 候补与终端交互

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/waitlist/waitlist.c` | 会话内候补队列、查找、取消、FIFO 转单 |
| `src/ui/ui.c` | 车次加载、菜单和输入校验、触发候补、退出清理 |
| `tests/test_waitlist.c` | 用替身验证候补和菜单并替换对应的占位断言 |

按 [waitlist.h](../../src/waitlist/waitlist.h) 和 [ui.h](../../src/ui/ui.h) 实现 `waitlist_destroy`、`waitlist_add`、`waitlist_find_by_phone`、`waitlist_cancel`、`waitlist_process`、`ui_run`。

**怎么测试**。在项目根目录运行以下命令。系统工具安装方式见 [项目 README](../../README.md)。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_waitlist --config Debug
ctest --test-dir build -C Debug -R '^test_waitlist$' --output-on-failure
```

## 按这个顺序写

- [ ] **基础｜菜单。** 用 `{0}` 初始化容器，先加载车次，再从输入流整行读菜单。接入查询排序、订票、查单和退票。手机号退票先列可退订单，再由用户确认一个订单号。退出时释放三类节点。
- [ ] **创新｜队列。** 自己定义节点，维护头尾指针。登记用 `train_availability` 检查是否暂时缺票且申请量可承载。按手机号查询，按候补号取消；队列清空时同步清空头尾。
- [ ] **创新｜自动候补。** 成功退票或取消后，UI 调用 `waitlist_process(&queue, &trains, &orders, &processed)`。队首用 `order_book` 订票，成功立即出队并计数；缺票保留队首，其他错误保留队首并报告。详见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[尝试为队首订票] --> B{成单成功}
    B -- 是 --> C[出队并检查下一条]
    B -- 否 --> D[保留队首并结束本轮]
```

## 至少测这些用例

`test_waitlist` 使用 A、B 替身。先调用两种 `mock_*_reset`，给 A 设置余票，给 B 设置 `book_status`，检查 `book_calls` 与 `last_request`。菜单测试可用 `tmpfile()` 准备输入及读取输出。

| 用例 | 预期 |
| --- | --- |
| 登记、按手机号查询、取消，再次入队 | 队列顺序和头尾正确，编号继续递增 |
| 队首缺票或 B 返回其他错误 | 队首保留；缺票正常结束，其他错误向上返回 |
| B 成单，或队列为空 | 成单条目出队；空队列返回成功，处理数为零 |
| G6154 韶关→郴州西两笔各 16 张，候补 32 张和 1 张，依次退票 | 第一次两条都等，第二次首条成单，下一条继续等 |
| 无效输入、超长行和 EOF | 输入可纠正，EOF 正常退出 |

## 交付

独立测试通过后接入真实 A/B。按 [项目 README](../../README.md) 运行正式程序和 `smoke`，接通查票后用一条真实查询取代冒烟脚本中的占位断言。将实际联调、流程图和关键代码填入 [C 报告模板](../reports/C模块报告.md)。

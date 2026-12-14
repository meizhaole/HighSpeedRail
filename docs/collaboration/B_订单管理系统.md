# B 订单管理系统

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/order/order.c` | 写订单单链表、查单、订退票、文件读写和重启回放 |
| `tests/test_order.c` | 把对应的 `HSR_NOT_IMPLEMENTED` 断言换成实际业务用例 |

**要实现或补全的函数**，按 [order.h](../../src/order/order.h) 的签名写。

| 功能 | 函数 |
| --- | --- |
| 管理容器和结果 | `order_create`、`order_destroy`、`order_results_free` |
| 加载并恢复余票 | `order_load`、`order_replay_active` |
| 订票和退票 | `order_book`、`order_refund` |
| 按订单号、手机号、候补号查单 | `order_find`、`order_find_by_phone`、`order_find_by_waitlist_id` |

**怎么测试**。在项目根目录执行。`test_order` 自带 A 的车次替身，可以独立运行。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_order --config Debug
ctest --test-dir build -C Debug -R '^test_order$' --output-on-failure
```

需要 C11 编译器和 CMake 3.21 或以上。macOS 和 Windows 的安装、配置及正式程序运行方式见 [项目 README](../../README.md)。

## 按这个顺序写

- [ ] **基础｜订单链表与查询。** 先定义节点，完成查单和释放。手机号查询返回有效和已退记录，按订单号升序。
- [ ] **基础｜订票。** 校验请求，调用 A 的 `train_reserve` 扣票，保存订单后才接入链表。普通订票的入口示例为 `order_book(orders, trains, &request, NULL, "data/orders.txt", &booked)`，容器由上层加载和回放。
- [ ] **拓展｜退票。** 按订单号全退，用 `train_restore` 恢复席位。重复退票返回 `HSR_ALREADY_REFUNDED`。手机号选单及退票后触发候补由 C 处理。
- [ ] **拓展｜持久化与重启。** 保存有效和已退订单，新编号取文件最大序列加一。启动时对初始库存只回放一次有效订单，失败时撤销已回放记录。
- [ ] **拓展｜候补重试与回滚。** 同一候补号和相同请求返回原订单。新订票保存失败时恢复席位，退票保存失败时重新扣票。文件格式和提交步骤见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[校验通过后尝试扣票] --> B{扣票成功}
    B -- 否 --> C[返回错误]
    B -- 是 --> D{订单文件提交成功}
    D -- 是 --> E[接入链表并返回订单]
    D -- 否 --> F[恢复席位并返回错误]
```

## 至少测这些用例

每个用例先调用 `mock_train_reset()`。设置 `reserve_status`、`restore_status` 模拟扣票或恢复结果。用 `reserve_calls`、`restore_calls` 核对调用次数，用 `reserve_script` 模拟回放第二笔时扣票失败。

| 用例 | 预期 |
| --- | --- |
| 订 HX101 青岚→星湾 1 张，按订单号和手机号查询 | 查到同一订单，且只扣一次 |
| A 报余票不足，或扣票后写文件失败 | 两种失败均保留原订单文件，扣票后写入失败时恢复席位 |
| 同一订单退两次，另测退票写入失败 | 重复退票只恢复一次，写入失败时撤销本次恢复 |
| 候补号重复提交同一请求 | 返回原订单，不重复扣票 |
| 用含有效、已退记录的文件重启，另测第二笔回放失败 | 只回放有效订单，编号延续，失败时撤销已回放的扣减 |

## 交付

公共头文件、错误码或文件格式如需调整，先和 A、C 对齐。用 `feature/b-order` 分支提交实现和测试，合并前与 A 验证真实扣票和回滚，再给 C 一条查询后退票的联调用例。在 [B 报告模板](../reports/B模块报告.md) 记录流程图、关键代码和实际测试结果。

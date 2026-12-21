# B 订单管理系统

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/order/order.c` | 会话内订单单链表、查单、订票和退票 |
| `tests/test_order.c` | 用车次替身验证订单行为并替换对应的占位断言 |

按 [order.h](../../src/order/order.h) 实现 `order_destroy`、`order_book`、`order_find`、`order_find_by_phone`、`order_refund`。

**怎么测试**。在项目根目录运行以下命令。系统工具安装方式见 [项目 README](../../README.md)。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_order --config Debug
ctest --test-dir build -C Debug -R '^test_order$' --output-on-failure
```

## 按这个顺序写

- [ ] **基础｜建链和查单。** 订单容器用 `{0}` 初始化。自己定义节点，从正整数 1 开始编号。按订单号查一条，按手机号复制有效和已退记录到调用者的数组，按编号升序。
- [ ] **基础｜订票。** 校验请求和容量，准备一个节点，再调用 A 的 `train_reserve`。失败就释放临时节点，成功才接入链表并确认编号。调用示例为 `order_book(&orders, &trains, &request, &id)`。
- [ ] **创新｜退票。** 按订单号定位有效订单，调用 `train_restore`，成功才标记已退。已退节点留在表中用于查单和重复退票校验。网页按手机号筛选订单。用户确认退票后，C 触发候补处理。详见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[校验并准备订单节点] --> B{扣票成功}
    B -- 是 --> C[挂链并确认订单号]
    B -- 否 --> D[释放临时节点并返回错误]
```

## 至少测这些用例

`test_order` 链接真实订单模块和 A 的替身。每个用例先调用 `mock_train_reset()`，配置 `reserve_status`、`restore_status`，检查调用次数和区间、张数。

| 用例 | 预期 |
| --- | --- |
| 成功订票，按编号和手机号查询 | 查到同一订单，扣票一次 |
| 余票不足 | 没有新订单，编号不变 |
| 同一订单退两次 | 首次恢复席位，第二次返回 `HSR_ALREADY_REFUNDED` |
| A 返回恢复失败 | 订单仍有效，可随后再次尝试 |

## 交付

`test_order` 通过后，与 A 验证真实分段扣减和恢复，给 C 一条按手机号查单后退票的用例。公共接口变更先与全组确认。流程图、关键代码和实际结果填写在 [B 报告模板](../reports/B模块报告.md)。

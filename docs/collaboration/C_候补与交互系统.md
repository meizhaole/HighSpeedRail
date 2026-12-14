# C 候补订票与终端交互

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/waitlist/waitlist.c` | 写候补链式队列、登记、查询、取消、自动转单和文件读写 |
| `src/ui/ui.c` | 写启动加载、终端菜单、输入校验、退票后触发候补及退出清理 |
| `tests/test_waitlist.c` | 把对应的 `HSR_NOT_IMPLEMENTED` 断言换成候补和菜单用例 |

**要实现或补全的函数**，按 [waitlist.h](../../src/waitlist/waitlist.h) 和 [ui.h](../../src/ui/ui.h) 的签名写。

| 功能 | 函数 |
| --- | --- |
| 管理队列和结果 | `waitlist_create`、`waitlist_destroy`、`waitlist_results_free` |
| 加载、登记、查询和取消 | `waitlist_load`、`waitlist_add`、`waitlist_find_by_phone`、`waitlist_cancel` |
| 处理队首和组织交互 | `waitlist_process`、`ui_run` |

**怎么测试**。在项目根目录执行。`test_waitlist` 自带 A、B 的替身，可以先测候补和菜单。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_waitlist --config Debug
ctest --test-dir build -C Debug -R '^test_waitlist$' --output-on-failure
```

需要 C11 编译器和 CMake 3.21 或以上。macOS 和 Windows 的配置及正式程序运行命令见 [项目 README](../../README.md)。

## 按这个顺序写

- [ ] **基础｜菜单。** 在 `ui_run` 创建容器，按 `train_load` → `order_load` → `order_replay_active` → `waitlist_load` → 首轮候补处理的顺序启动。菜单按整行读取，支持车次查询、排序、订票、查单和退票。手机号退票先列出可退订单，再让用户确认一笔订单号。退出时释放容器。
- [ ] **拓展｜候补队列。** 维护队首和队尾。登记调用 `train_availability`，只接收当前余票不足且初始容量足够的申请。取消前用 `order_find_by_waitlist_id` 检查是否已成单。
- [ ] **拓展｜转单。** 按入队顺序处理。调用示例为 `order_book(orders, trains, &entry.request, entry.id, order_path, &booked)`。队首缺票时结束本轮，退票或取消候补成功后触发新一轮。
- [ ] **拓展｜文件与重试。** 保存队列和已发最大候补号。订单提交后，先保存移除队首后的候补文件，再移除内存中的队首。候补文件保存失败时保留队首，用同一候补号重试。启动和写入细节见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[用队首候补号尝试订票] --> B{订单确认}
    B -- 缺票或错误 --> C[保留队首并结束本轮]
    B -- 成功 --> D{出队文件提交成功}
    D -- 否 --> C
    D -- 是 --> E[出队并处理下一条]
```

## 至少测这些用例

先调用 `mock_train_reset()` 和 `mock_order_reset()`。给 A 替身设置余票和容量，给 B 的 `book_script` 注入订票结果，检查 `book_calls` 和 `last_source_waitlist_id`。菜单测试用 `tmpfile()` 准备输入和读取输出。

| 用例 | 预期 |
| --- | --- |
| HX101 青岚→星湾现余 0、容量 2，候补 2 张，清空后再入队 | 登记和查询正常，队首队尾状态正确，编号继续递增 |
| 先买两笔各 1 张，再候补 2 张和 1 张，依次退掉两笔 | 第一次退票时两条都等待。第二次退票后队首成单，下一条继续等待 |
| B 成单后，候补文件保存失败，再跑一次 | 用同一候补号找回原订单，出队且不重复扣票 |
| 第一条出队后，下一条订票出错 | `processed` 为 1，下一条仍在队首 |
| 菜单输错、输入过长或遇到 EOF | 错误输入可重试，EOF 正常退出 |

## 交付

合并后按 [项目 README](../../README.md#编译运行和测试) 跑全组共用的 `smoke`。接通真实车次查询后，在 `tests/smoke.cmake` 中用一条固定查询及预期车次号替换“业务功能未实现”的检查。

公共接口、`src/main.c` 和正式程序冒烟测试的调整先与 A、B 对齐。用 `feature/c-waitlist-ui` 提交实现和测试，接入真实 A/B 后从项目根目录跑正式程序，验证查票、退票触发候补和重启。用 [C 报告模板](../reports/C模块报告.md) 记录流程图、关键代码和真实联调结果。

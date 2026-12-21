# B 订单管理系统模块实验报告

姓名：________　学号：________　开发分支：`feature/b-order`　环境：Windows 11 + MinGW TDM-GCC 4.9.2 + CMake 4.5.1，C11　日期：2026-12-21

> 本文是三人课设报告中的 B 模块材料。订单模块只管理自己的链表节点，车次分段扣减与恢复由 A 的 `train.c` 提供，终端菜单与候补队列由 C 实现。下文所有数据均来自本机实际编译与运行，可用第 6 节命令复现；正式联调使用仓库 `data/trains.txt` 的真实车次样例。

## 1. 系统功能与本人职责

本系统是一次会话内的高铁票务终端：启动时从 `data/trains.txt` 装载车次与逐段初始余票，乘客可以查询车次、订票、查单、退票，余票不足时登记候补，退票或取消候补后由候补队列按 FIFO 自动转单。车次、订单、候补三类数据分别由三个模块各自维护链表或队列，公共类型与状态码定义在 `include/common.h`，行为契约在 `docs/interface.md`，任何人修改公共约定都要先与全组确认。订单和候补只在本次运行内有效，退出时逐个释放节点，不做文件持久化。

我负责 B 订单管理系统，交付 `src/order/order.c` 与 `tests/test_order.c` 两个文件，实现 `order_destroy`、`order_book`、`order_find`、`order_find_by_phone`、`order_refund` 五个接口。职责可以概括为三件事：其一，用单链表保存本次会话的全部订单，订单号从正整数 1 开始递增，只有订票成功才确认编号；其二，提供按订单号查单和按手机号复制订单快照两种查询，快照包含有效和已退订单并按编号升序排列，供 C 的菜单展示并按手机号筛选可退记录；其三，办理退票时先请 A 恢复对应区间的席位，恢复成功才把订单标记为已退，已退节点仍留在链表内用于查单和重复退票校验。B 不直接改动车次余票数组，也不读写数据文件；所有扣票、恢复都经 A 的 `train_reserve`、`train_restore` 完成，错误码原样向上传递，使 C 的 `waitlist_process` 能据 `HSR_INSUFFICIENT_SEATS` 保留队首、据其他错误码暂停处理。

## 2. 数据结构与设计原理

`OrderStore` 是调用者用 `{0}` 初始化的容器，只含 `struct OrderNode *head` 和 `int last_id` 两个字段。由于头文件已经固定了容器结构，模块不能私自增加 `count` 或 `tail` 字段，所以每次订票前用 `order_count` 遍历一次链表检查是否达到 `HSR_MAX_ORDERS`（100），并用尾插把新节点挂到链尾。节点布局定义在 `order.c` 内部：

```c
struct OrderNode {
    Order data;              /* id、TicketRequest request、int refunded */
    struct OrderNode *next;
};
```

`Order` 内嵌公共类型 `TicketRequest`（`Trip trip` + `char phone[HSR_PHONE_SIZE]` + `int quantity`）和 `int refunded`，其中 `refunded` 为 0 表示有效、1 表示已退票。节点保存请求的完整副本，而不是指向菜单输入缓冲区的指针，因此菜单栈上的临时字符数组失效后订单内容依旧完整；查询快照 `OrderResults` 同样按值复制，调用者拿到的是独立数组，退出或销毁订单表都不会产生悬空指针。

编号规则是"成功后才确认"：`last_id` 记录上一次已确认的订单号，`order_book` 成功挂链后令 `node->data.id = store->last_id + 1` 并更新 `last_id`。扣票失败、参数非法、内存不足或达到上限时都不改 `last_id`，所以失败尝试不占用号码；`last_id == INT_MAX` 时返回 `HSR_LIMIT_REACHED`，避免整数溢出。编号属于会话内状态，退出或 `order_destroy` 后清零，下次运行重新从 1 开始，与候补号相互独立。已退节点保留在链表中，既保证按手机号查询能看到历史订单，也让重复退票能返回 `HSR_ALREADY_REFUNDED` 而不再调用 A 恢复席位。

| 操作 | 时间复杂度 | 说明 |
| --- | --- | --- |
| `order_book` | O(n) | 计数与尾插各遍历一次链表；n ≤ 100，另加 A 的扣票开销 |
| `order_find` | O(n) | 按编号顺序查找，成功后复制一条记录 |
| `order_find_by_phone` | O(n) + O(n²) | 遍历链表复制匹配项，再用插入排序保证按编号升序；n ≤ 100，常数很小 |
| `order_refund` | O(n) | 定位订单，再加 A 的恢复开销 |
| `order_destroy` | O(n) | 逐个释放，额外空间 O(1) |

空间上每个节点存一份请求，总空间 O(n)。按订单号查单没有索引，只能遍历，这是单链表的必然代价；在 100 条上限内完全可以接受。按手机号查单需要把有效和已退记录一起复制到 `OrderResults.items`，复制前先检查 `count < HSR_MAX_ORDERS`，杜绝数组越界。链表按编号升序插入使快照自然有序，插入排序只是防御性措施：如果容器被外部代码改动，查询结果仍满足公共接口规定的升序。查询失败时 `*out`、`*out_id` 保持原值，列表查不到记录时返回 `HSR_OK` 且 `count = 0`，这些细节都与 `docs/interface.md` 一致。

## 3. 算法流程图

### 3.1 订票 `order_book`

```mermaid
flowchart TD
    A[接收 store / trains / request / out_id] --> B{容器指针、输出指针、请求字段合法}
    B -- 否 --> Z1[返回 HSR_INVALID_ARGUMENT]
    B -- 是 --> C{链表条数 < 100 且 last_id 未到 INT_MAX}
    C -- 否 --> Z2[返回 HSR_LIMIT_REACHED]
    C -- 是 --> D[预分配临时节点：复制请求、id 置 0、refunded 置 0]
    D --> E{分配成功}
    E -- 否 --> Z3[返回 HSR_NO_MEMORY]
    E -- 是 --> F[调用 A 的 train_reserve 扣票]
    F --> G{扣票成功}
    G -- 否 --> H[释放临时节点，原样返回 A 的错误码<br>链表、编号、out_id 均不变]
    G -- 是 --> I[确认编号 last_id + 1，尾插挂链]
    I --> J[更新 last_id，写回 out_id，返回 HSR_OK]
```

### 3.2 退票 `order_refund`

```mermaid
flowchart TD
    A[按订单号遍历链表] --> B{参数合法}
    B -- 否 --> Z1[返回 HSR_INVALID_ARGUMENT]
    B -- 是 --> C{找到该订单}
    C -- 否 --> Z2[返回 HSR_NOT_FOUND]
    C -- 是 --> D{refunded 已为 1}
    D -- 是 --> Z3[返回 HSR_ALREADY_REFUNDED，不调用 A]
    D -- 否 --> E[调用 A 的 train_restore 恢复区间席位]
    E --> F{恢复成功}
    F -- 否 --> Z4[原样返回 A 的错误码，订单仍有效可重试]
    F -- 是 --> G[refunded 置 1，节点留在表中，返回 HSR_OK]
```

两张图分别标出了协作文档要求的预分配、扣票失败、恢复失败与重复退票四个判断点。订票图中"扣票成功"是唯一改变链表和编号的分支；退票图中"恢复成功"是唯一改变订单状态的分支。

## 4. 实现过程

实现顺序遵循协作文档：先建链、查单，再订票，最后退票。第一步把 `order_destroy` 写成逐个 `free` 后 `*store = (OrderStore){0}`，这样会话结束或加载失败时不会泄漏节点，重复销毁、`destroy(NULL)` 都安全。第二步实现 `order_find` 和 `order_find_by_phone`，前者命中时 `*out = p->data`，失败时不改 `out`；后者按手机号比较 `p->data.request.phone`，复制有效和已退记录后插入排序并写 `count`。第三步实现订票，第四步实现退票，最后补齐 10 个测试用例。

**为什么在扣票前完成分配。** 订票涉及两个不可随意回滚的动作：A 扣减分段余票，以及本模块挂链并确认编号。若先扣票再 `malloc`，一旦内存不足，就得反向调用 `train_restore` 回滚，而恢复本身也可能失败，余票与订单表就会出现不一致。现在的顺序是先完成所有本地校验和节点分配，把节点内容准备好但 `id` 暂置 0、不挂链，再调用一次 `train_reserve`：

```c
    node = malloc(sizeof *node);
    if (node == NULL) {
        return HSR_NO_MEMORY;
    }
    node->data.id = 0;
    node->data.request = *request;
    node->data.refunded = 0;
    node->next = NULL;

    status = train_reserve(trains, &request->trip, request->quantity);
    if (status != HSR_OK) {
        free(node);
        return status;          /* 席位和订单表保持原样 */
    }
    node->data.id = store->last_id + 1;
    order_append(store, node);
    store->last_id = node->data.id;
    *out_id = node->data.id;
```

扣票失败时只需 `free(node)`，不需要任何跨模块补偿；成功时链表、编号、`out_id` 在同一次无失败点的代码段内一起更新。请求校验放在最前面：手机号必须是 11 位 ASCII 数字且 12 字节内有结束符，车次号 1–15 位大写字母或数字，站名 1–63 字节、无控制字符、首尾空格及 `|@;,` 分隔符，起终点不能相同，张数在 1–9999 之间。校验函数只在本文件内可见，没有修改 `common.h` 或 `order.h`，符合"公共接口变更先与全组确认"的要求。

**为什么恢复成功后才改变订单状态。** 退票的对外语义是"席位已经还给 A，订单变成已退"。如果先写 `refunded = 1` 再调 `train_restore`，恢复失败（例如重复恢复导致超过初始容量而返回 `HSR_CONFLICT`，或替身模拟的 `HSR_NO_MEMORY`）时，订单会被错误地标记为已退，乘客的票既不能再用，席位也没有回到库存。现在的状态转移只有一条路径：

```c
    status = train_restore(trains, &p->data.request.trip,
                           p->data.request.quantity);
    if (status != HSR_OK) {
        return status;          /* 订单仍有效，可随后再次尝试 */
    }
    p->data.refunded = 1;
```

`refunded` 同时也是重复退票的判断依据：已退节点保留在链表中，第二次退票直接返回 `HSR_ALREADY_REFUNDED`，`restore_calls` 不再增加。所有来自 A 的错误码都原样透传，B 不做改写，这样 C 的 `waitlist_process` 才能按公共接口规范区分"余票不足，保留队首"与其他错误。

## 5. 实验结果与分析

**独立测试**：按协作文档命令配置并构建 `test_order`，链接真实 `order.c` 与 A 的替身 `mock_train.c`；替身记录 `reserve_calls`、`restore_calls`、最后一次行程与张数。最终输出 `[test_order] 10 个用例，561 项断言全部通过。`，`ctest --test-dir build -C Debug -R '^test_order$'` 为 `Passed 0.15 sec`，`-Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes` 编译 B 的两个文件零警告。

| 验收场景 | 输入或命令 | 预期 | 实测、结论或截图编号 |
| --- | --- | --- | --- |
| 订票及按订单号、手机号查询 | `mock_train.reserve_status = HSR_OK`，`order_book(&orders,&trains,&request,&id)` 后 `order_find`、`order_find_by_phone` | 查到同一订单，扣票一次 | `id == 1`；两条查询的编号、车次、区间、张数、手机号一致；`reserve_calls == 1`、`restore_calls == 0`，替身记录的行程为 G6154 广州南→郴州西 2 张。与预期一致 |
| 余票不足时保持订单状态 | `mock_train_reset()` 默认 `reserve_status = HSR_INSUFFICIENT_SEATS` | 没有新订单，编号不变 | 返回 `HSR_INSUFFICIENT_SEATS`，`out_id` 仍为 -7，`head == NULL`、`last_id == 0`，`reserve_calls == 1`；随后改为 `HSR_OK` 再订票得到 1 号，编号未被占用。与预期一致 |
| 首次退票和重复退票 | `restore_status = HSR_OK`，对同一订单号连续 `order_refund` 两次 | 首次恢复席位，第二次返回 `HSR_ALREADY_REFUNDED` | 首次 `HSR_OK` 且 `restore_calls == 1`，替身记录韶关→郴州西 16 张；`order_find` 显示 `refunded == 1`；第二次返回 `HSR_ALREADY_REFUNDED` 且 `restore_calls` 不再增加。与预期一致 |
| 恢复失败时订单状态 | `restore_status` 依次为 `HSR_CONFLICT`、`HSR_NO_MEMORY`，再改为 `HSR_OK` | 订单仍有效，可随后再次尝试 | 两次失败均原样透传错误码，`refunded == 0` 且按手机号仍能查到有效记录；恢复成功后 `refunded == 1`，`restore_calls` 累计 3。与预期一致 |
| 参数与请求校验 | 空指针、10 位/含字母手机号、小写车次、同站、含分隔符站名、张数 0 或 10000 | `HSR_INVALID_ARGUMENT`，不触碰 A | 30 余个非法组合全部返回参数错误，`reserve_calls == 0`、`availability_calls == 0`，`out_id`、`*out`、快照均保持原值 |
| 扣票错误码透传 | 替身依次返回 7 种状态码 | 不挂链、不占号、不泄漏临时节点 | 7 次均原样返回且 `head == NULL`、`last_id == 0`，`reserve_calls` 逐次递增；恢复成功后首单仍为 1 号 |
| 按手机号查单与容量 | 两个手机号共 3 单，退掉 1 单后查询；再连续订满 100 单 | 有效与已退记录都在、按编号升序；满额返回 `HSR_LIMIT_REACHED` | 快照 `count` 与编号顺序正确；100 单快照恰好 100 条且升序，第 101 单返回 `HSR_LIMIT_REACHED` 且 `reserve_calls` 不再增加；`last_id = INT_MAX` 同样被拒绝；`order_destroy` 后编号重置为 1 |
| 给 C 的联调用例 | 按手机号筛出可退订单 → 确认编号 → 退票 → 缺票转单分支 | 不误退、不重复恢复，缺票返回 `HSR_INSUFFICIENT_SEATS` | 选中的 1 号退票成功后 2 号仍有效；`HSR_ALREADY_REFUNDED` 不再调用 A；缺票时 `last_id == 3`，恢复余票后转单得到 4 号 |

**与 A 的真实分段扣减/恢复联调**：把 `order.c` 与仓库 `main` 上 A 已实现的 `train.c` 一起编译，加载 `data/trains.txt`，对 G6154 韶关→郴州西（初始 32 张）做 31 项断言，输出 `[integration] 真实 train.c + 真实 order.c：31 项断言全部通过。`。两单各 16 张扣减后区间余票 32→0，相邻分段广州南→韶关（46）、郴州西→衡阳东（28）始终不变；余票为 0 时再订 1 张返回 `HSR_INSUFFICIENT_SEATS`；把余票人为恢复到初始容量后办理退票，A 返回 `HSR_CONFLICT`，订单保持有效，符合"恢复失败时订单仍有效"；回到满员后正常退票使余票恢复 16 张，重复退票不再改变余票。这验证了 B 没有绕过 A 自行改动余票，也没有在 A 失败时私自改状态。

**与 C 的菜单/候补端到端实测**：用 C 的 PR 分支 `feature/c-waitlist-ui` 的 `ui.c`、`waitlist.c` 与本次 B 实现一起编译正式程序，按第 6 节的输入序列回放，得到：订票成功订单号 1、2 → 按手机号 13800000000 查到两条 `[有效]` 记录 → 按手机号退票选 1 号，输出"退票成功，订单号：1"，候补处理本轮转单 0 笔 → 登记 32 张候补得到候补号 1 → 按订单号退掉 2 号后输出"候补处理：本轮已转单 1 笔"，查询手机号 13700000000 看到"订单号 3 [有效] G6154 韶关 → 郴州西 32 张" → 再按手机号 13800000000 退票时提示"没有可退订单"。这说明按手机号查单后退票、已退过滤和候补转单依赖的 `order_book`/`order_refund` 行为都符合公共接口规范。

**复现步骤与差异分析**：完整构建与运行命令见第 6 节；上述终端输出可用输入序列原样复现，作为报告截图对应的实测记录。预期与实测之间没有功能差异，唯一需要说明的环境差异有两点：本机默认 PATH 中没有 cmake/gcc，验证时临时使用便携 CMake 4.5.1 与 Dev-C++ 自带 MinGW，并在 Windows 上给配置命令加 `-G "MinGW Makefiles"`，CMake 命令的语义与协作文档完全一致；全量 `ctest` 4 项中 `smoke`、`test_order`、`test_waitlist` 通过，`test_train` 仍写着骨架占位断言 `train_load(...) == HSR_NOT_IMPLEMENTED`，与 A 已实现的 `train.c` 不匹配，属于 A 的测试用例待更新，B 未改动该文件，也不影响 `test_order` 的独立结果。另外本机代理阻断 `github.com` 且未配置 GitHub 凭据，分支提交在本机完成后需由有权限的成员推送或开 PR。

## 6. 关键代码与程序附录

关键接口（[src/order/order.h](../../src/order/order.h)，本次未修改）：

```c
typedef struct {
    struct OrderNode *head;
    int last_id;
} OrderStore;

void order_destroy(OrderStore *store);
HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id);
HsrStatus order_find(const OrderStore *store, int id, Order *out);
HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out);
HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id);
```

`order_book` 的预分配与扣票、`order_refund` 的状态转移代码已在第 4 节给出；完整实现见 [src/order/order.c](../../src/order/order.c)。单元测试见 [tests/test_order.c](../../tests/test_order.c)，替身见 [tests/mocks/mock_train.c](../../tests/mocks/mock_train.c) 与 [mock_train.h](../../tests/mocks/mock_train.h)，断言宏见 [tests/test_support.h](../../tests/test_support.h)。10 个用例依次为：成功订票并查单、余票不足、同一订单退两次、恢复失败后重试、参数与请求校验、错误码透传、按手机号查单与升序、100 单与 `INT_MAX` 上限、销毁与替身自检、给 C 的菜单与候补用例。每个用例先 `mock_train_reset()`，再配置 `reserve_status`/`restore_status`，并检查调用次数、区间与张数。

从项目根目录复现（Windows + MinGW 时加生成器参数，其他平台按协作文档原命令即可）：

```sh
cmake -S . -B build -G "MinGW Makefiles" -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_order --config Debug
ctest --test-dir build -C Debug -R '^test_order$' --output-on-failure
./build/test_order.exe
ctest --test-dir build -C Debug --output-on-failure
```

给 C 的菜单回放输入序列（每行一次输入，工作目录含 `data/trains.txt`）：`2` → G6154 / 韶关 / 郴州西 / 16 / 13800000000 → `2` 重复一次 → `3`、`2`、13800000000 查单 → `4`、`2`、13800000000、`1` 按手机号退票 → `5`、G6154 / 韶关 / 郴州西 / 32 / 13700000000 登记候补 → `4`、`1`、`2` 按订单号退票并触发自动转单 → `3`、`2`、13700000000 查看转出的订单 3。

本次交付只改动 `src/order/order.c`、`tests/test_order.c` 与本报告；`include/common.h`、`src/order/order.h`、`docs/interface.md`、其他模块源码与数据样例均未修改，公共接口无需全组重新确认。

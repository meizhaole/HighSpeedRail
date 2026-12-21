# B 订单管理系统模块实验报告

姓名：崔若航 学号：202534630106　开发分支：`feature/b-order`　环境：Windows 11 + MinGW TDM-GCC 4.9.2 + CMake 4.5.1，C11　日期：2026-12-21

> 本文是三人课设报告中的 B 模块材料。订单模块管理本会话的订单节点，车次分段扣减与恢复由 A 的 `train.c` 提供。第 5、6 节记录 B 的测试结果和历史终端联调的复现方法，联调使用仓库 `data/trains.txt` 中的车次样例。

## 1. 系统功能与本人职责

本报告中的历史终端联调以一次会话为单位：启动时从 `data/trains.txt` 装载车次与逐段初始余票，乘客可以查询车次、订票、查单、退票，余票不足时登记候补，退票或取消候补后由候补队列按 FIFO 自动转单。车次、订单、候补三类数据分别由三个模块各自维护链表或队列，公共类型与状态码定义在 `include/common.h`，行为契约在 `docs/interface.md`，任何人修改公共约定都要先与全组确认。订单和候补只在本次运行内有效，退出时逐个释放节点，不做文件持久化。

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

**独立测试**。按第 6 节构建并运行 `test_order`。该目标链接 B 的 `order.c` 与 A 的替身 `mock_train.c`，替身记录 `reserve_calls`、`restore_calls`、最后一次行程与张数。复核输出为 `[test_order] 10 个用例，561 项断言全部通过。`。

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

**历史终端联调实测**。使用 C 的历史终端提交 `3c11c72` 中的程序入口和菜单，搭配验收快照 `10c2bbf` 中的 A、B、C 业务源码及车次数据。验收快照的正式演示入口为 `web/yuntu-rail.html`。按第 6 节回放，两笔 16 张的订票分别生成订单 1 和 2。按手机号查到两笔订单后，选中订单 1 退票，本轮转单 0 笔。登记 32 张候补后退掉订单 2，终端显示“本轮已转单 1 笔”。按候补手机号查到订单 3，状态为有效，区间为 G6154 韶关至郴州西，张数为 32。原订票手机号随后提示“没有可退订单”。

**全量测试复核**。在 macOS、Apple Clang 和 Node.js 环境下，按第 6 节构建全部测试目标后运行 CTest。共运行 4 项，`test_web`、`test_order`、`test_waitlist` 通过，`test_train` 失败。失败位置为 `tests/test_train.c:21`，该断言仍期望 `train_load` 返回骨架状态 `HSR_NOT_IMPLEMENTED`，实际车次文件已成功加载。B 的独立测试通过。

## 6. 关键代码与程序附录

关键接口（[src/order/order.h](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/src/order/order.h)，本次未修改）：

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

`order_book` 的预分配与扣票、`order_refund` 的状态转移代码已在第 4 节给出；完整实现见 [src/order/order.c](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/src/order/order.c)。单元测试见 [tests/test_order.c](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/tests/test_order.c)，替身见 [tests/mocks/mock_train.c](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/tests/mocks/mock_train.c) 与 [mock_train.h](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/tests/mocks/mock_train.h)，断言宏见 [tests/test_support.h](https://github.com/meizhaole/HighSpeedRail/blob/10c2bbf322b3353abaaef5809f1b11960e54f951/tests/test_support.h)。10 个用例依次为：成功订票并查单、余票不足、同一订单退两次、恢复失败后重试、参数与请求校验、错误码透传、按手机号查单与升序、100 单与 `INT_MAX` 上限、销毁与替身自检、给 C 的菜单与候补用例。每个用例先 `mock_train_reset()`，再配置 `reserve_status`/`restore_status`，并检查调用次数、区间与张数。

### 6.1 固定复现版本

在准备存放复现副本的目录中运行以下命令。后续命令均从该副本的仓库根目录执行。CMake 须为 3.21 或更新版本。若要运行网页测试，请先安装 Node.js，确保配置时能找到 `node`。

```sh
git clone https://github.com/meizhaole/HighSpeedRail.git HighSpeedRail-report
cd HighSpeedRail-report
git switch --detach 10c2bbf322b3353abaaef5809f1b11960e54f951
```

### 6.2 运行 B 独立测试和全量测试

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_order --config Debug
ctest --test-dir build -C Debug -V -R '^test_order$' --output-on-failure
```

Windows 使用 MinGW 时，在首次配置命令中加上 `-G "MinGW Makefiles"`，并确保 `gcc` 和 `mingw32-make` 已加入 PATH。用 CTest 启动测试，便于在不同平台使用同一条命令。

运行全量测试时，先构建全部目标，再执行全量 CTest。

```sh
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

配置时找到 Node.js 会注册 `test_web`。按此快照复现时，预期见第 5 节。三个成员测试均由 CMake 注册，其中 `test_train` 会报告第 21 行的占位断言失败。

### 6.3 回放历史终端菜单

以下命令将历史菜单和入口解包到 `build/terminal`，并与复现快照中的真实 `train.c`、`order.c`、`waitlist.c` 一起编译。

```sh
cmake -E make_directory build/terminal
git archive --format=tar --output=build/terminal/cli.tar 3c11c724379dd8920e94698f656081ac1bb82b6c src/main.c src/ui src/request_checks.h
cmake -E chdir build/terminal cmake -E tar xf cli.tar
cc -std=c11 -Iinclude -Isrc/train -Isrc/order -Isrc/waitlist -Ibuild/terminal/src/ui build/terminal/src/main.c build/terminal/src/ui/ui.c src/train/train.c src/order/order.c src/waitlist/waitlist.c -o build/terminal/high_speed_rail
./build/terminal/high_speed_rail
```

Windows + MinGW 下将编译命令开头的 `cc` 换成 `gcc`，输出文件名加上 `.exe`，再从仓库根目录运行 `./build/terminal/high_speed_rail.exe`。程序从工作目录读取 `data/trains.txt`。

按下表从上到下输入，每个反引号中的值单独输入并按回车。手机号均为演示用示例。

| 操作 | 依次输入 | 应观察到的结果 |
| --- | --- | --- |
| 订第一笔 | `2` → `G6154` → `韶关` → `郴州西` → `16` → `13800000000` | 订单 1 |
| 订第二笔 | `2` → `G6154` → `韶关` → `郴州西` → `16` → `13800000000` | 订单 2 |
| 按手机号查单 | `3` → `2` → `13800000000` | 订单 1、2 均有效 |
| 按手机号筛选并退订单 1 | `4` → `2` → `13800000000` → `1` | 订单 1 退票成功，转单 0 笔 |
| 登记候补 | `5` → `G6154` → `韶关` → `郴州西` → `32` → `13700000000` | 候补号 1 |
| 按订单号退订单 2 | `4` → `1` → `2` | 订单 2 退票成功，转单 1 笔 |
| 查询候补手机号 | `3` → `2` → `13700000000` | 有效订单 3，32 张 |
| 再筛原手机号的可退订单 | `4` → `2` → `13800000000` | 提示“没有可退订单” |
| 退出 | `0` | 结束本次会话 |

本次交付只改动 `src/order/order.c`、`tests/test_order.c` 与本报告；`include/common.h`、`src/order/order.h`、`docs/interface.md`、其他模块源码与数据样例均未修改，公共接口无需全组重新确认。

#B 的独立单元测试
/*
 * B 的独立单元测试：链接真实 order.c 与 A 的替身 mock_train.c。
 * 每个用例先 mock_train_reset()，再配置 reserve_status / restore_status，
 * 检查调用次数、区间和张数，并核对订单表与编号是否保持原样。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "mock_train.h"
#include "order.h"
#include "test_support.h"

static int case_count;
static int check_count;

#define EXPECT(expression)                                                       \
    do {                                                                         \
        ++check_count;                                                            \
        CHECK(expression);                                                        \
    } while (0)

/* 避免 GCC 4.x 对嵌套结构体 {0} 初始化的 -Wmissing-braces 噪声。 */
#define ZERO(object) memset(&(object), 0, sizeof(object))

static void case_begin(const char *name)
{
    ++case_count;
    printf("[%02d] %s\n", case_count, name);
}

static TicketRequest make_request(const char *phone, const char *train_id,
                                 const char *origin, const char *destination,
                                 int quantity)
{
    TicketRequest request;
    ZERO(request);

    strcpy(request.trip.train_id, train_id);
    strcpy(request.trip.origin, origin);
    strcpy(request.trip.destination, destination);
    strcpy(request.phone, phone);
    request.quantity = quantity;
    return request;
}

/* 替身记录的行程是否与请求一致（车次、正向区间）。 */
static void expect_reserve_trip(const TicketRequest *request)
{
    EXPECT(strcmp(mock_train.last_reserve_trip.train_id, request->trip.train_id) == 0);
    EXPECT(strcmp(mock_train.last_reserve_trip.origin, request->trip.origin) == 0);
    EXPECT(strcmp(mock_train.last_reserve_trip.destination, request->trip.destination) == 0);
    EXPECT(mock_train.last_reserve_quantity == request->quantity);
}

static void expect_restore_trip(const TicketRequest *request)
{
    EXPECT(strcmp(mock_train.last_restore_trip.train_id, request->trip.train_id) == 0);
    EXPECT(strcmp(mock_train.last_restore_trip.origin, request->trip.origin) == 0);
    EXPECT(strcmp(mock_train.last_restore_trip.destination, request->trip.destination) == 0);
    EXPECT(mock_train.last_restore_quantity == request->quantity);
}

/* 必测 1：成功订票后按编号和手机号都能查到同一订单，且只扣票一次。 */
static void case_book_and_find(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = -1;
    HsrStatus status;

    case_begin("成功订票，按订单号和手机号查询到同一订单，扣票一次");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    status = order_book(&orders, &trains, &request, &id);
    EXPECT(status == HSR_OK);
    EXPECT(id == 1);
    EXPECT(orders.last_id == 1 && orders.head != NULL);
    EXPECT(mock_train.reserve_calls == 1);
    expect_reserve_trip(&request);
    EXPECT(mock_train.restore_calls == 0);

    status = order_find(&orders, id, &order);
    EXPECT(status == HSR_OK);
    EXPECT(order.id == 1 && order.refunded == 0);
    EXPECT(strcmp(order.request.phone, request.phone) == 0);
    EXPECT(strcmp(order.request.trip.train_id, "G6154") == 0);
    EXPECT(strcmp(order.request.trip.origin, "广州南") == 0);
    EXPECT(strcmp(order.request.trip.destination, "郴州西") == 0);
    EXPECT(order.request.quantity == 2);

    status = order_find_by_phone(&orders, request.phone, &results);
    EXPECT(status == HSR_OK);
    EXPECT(results.count == 1);
    EXPECT(results.items[0].id == order.id);
    EXPECT(results.items[0].request.quantity == order.request.quantity);
    EXPECT(results.items[0].refunded == 0);
    EXPECT(mock_train.reserve_calls == 1);   /* 查询不碰 A */
    EXPECT(mock_train.restore_calls == 0);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 2：余票不足时不建单、不占编号，之后成功订票仍从 1 开始。 */
static void case_no_seats(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = -7;

    case_begin("余票不足：没有新订单、编号不变，替身只被调用一次");
    mock_train_reset();   /* 默认 reserve_status = HSR_INSUFFICIENT_SEATS */

    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_INSUFFICIENT_SEATS);
    EXPECT(id == -7);                       /* 失败时 out_id 保持原值 */
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(mock_train.reserve_calls == 1);
    expect_reserve_trip(&request);
    EXPECT(mock_train.restore_calls == 0);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);

    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1 && orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 3：同一订单退两次，首次恢复席位，第二次返回 HSR_ALREADY_REFUNDED。 */
static void case_refund_twice(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("同一订单退两次：首次恢复席位，第二次返回 HSR_ALREADY_REFUNDED");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, id) == HSR_OK);
    EXPECT(mock_train.restore_calls == 1);
    expect_restore_trip(&request);
    EXPECT(mock_train.reserve_calls == 1);   /* 退票不重复扣票 */

    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 1);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].refunded == 1);

    EXPECT(order_refund(&orders, &trains, id) == HSR_ALREADY_REFUNDED);
    EXPECT(mock_train.restore_calls == 1);  /* 重复退票不再调用 A */
    EXPECT(orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 必测 4：A 恢复失败时订单仍有效，可随后再次尝试。 */
static void case_restore_failure(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "长沙南", 3);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("A 返回恢复失败：订单仍有效，恢复成功后才标记已退");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1);

    /* 默认 restore_status = HSR_CONFLICT：恢复超过初始容量 */
    EXPECT(order_refund(&orders, &trains, id) == HSR_CONFLICT);
    EXPECT(mock_train.restore_calls == 1);
    expect_restore_trip(&request);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 0);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].id == 1);
    EXPECT(results.items[0].refunded == 0);

    mock_train.restore_status = HSR_NO_MEMORY;
    EXPECT(order_refund(&orders, &trains, id) == HSR_NO_MEMORY);
    EXPECT(mock_train.restore_calls == 2);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 0);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, id) == HSR_OK);
    EXPECT(mock_train.restore_calls == 3);
    EXPECT(order_find(&orders, id, &order) == HSR_OK);
    EXPECT(order.refunded == 1);
    EXPECT(order_refund(&orders, &trains, id) == HSR_ALREADY_REFUNDED);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 参数与请求校验：非法输入不触碰 A，失败时输出参数保持原值。 */
static void case_invalid_arguments(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    TicketRequest bad;
    Order order;
    OrderResults results;
    int id = 77;

    case_begin("参数与请求校验：非法输入不扣票，输出参数保持原值");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    order = (Order){999, {{"X", "A", "B"}, "00000000000", 1}, 0};
    ZERO(results);
    results.count = 77;
    results.items[0].id = 888;

    EXPECT(order_book(NULL, &trains, &request, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, NULL, &request, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, &trains, NULL, &id) == HSR_INVALID_ARGUMENT);
    EXPECT(order_book(&orders, &trains, &request, NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(id == 77);

    EXPECT(order_find(NULL, 1, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 0, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, -1, &order) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 1, NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order.id == 999 && strcmp(order.request.trip.train_id, "X") == 0);

    EXPECT(order_find_by_phone(NULL, request.phone, &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, NULL, &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "1380013800", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "1380013800a", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(order_find_by_phone(&orders, "13800138000", NULL) == HSR_INVALID_ARGUMENT);
    EXPECT(results.count == 77 && results.items[0].id == 888);

    EXPECT(order_refund(NULL, &trains, 1) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, NULL, 1) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, &trains, 0) == HSR_INVALID_ARGUMENT);
    EXPECT(order_refund(&orders, &trains, 99) == HSR_NOT_FOUND);

    /* 手机号：10 位、含字母、12 字节内无结束符 */
    bad = request; strcpy(bad.phone, "1380013800");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.phone, "1380013800a");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.phone[HSR_PHONE_SIZE - 1] = '7';
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 车次号：空、小写、非法字符 */
    bad = request; strcpy(bad.trip.train_id, "");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.train_id, "g6154");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.train_id, "G6154-1");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 站名：空、同站、首尾空格、分隔符、控制字符 */
    bad = request; strcpy(bad.trip.origin, "");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.destination, "广州南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, " 广州南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州南 ");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州|南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.origin, "广州;南");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; strcpy(bad.trip.destination, "郴州\t西");
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    /* 张数：0、负数、超过 9999 */
    bad = request; bad.quantity = 0;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.quantity = -3;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);
    bad = request; bad.quantity = HSR_MAX_SEATS_PER_SEGMENT + 1;
    EXPECT(order_book(&orders, &trains, &bad, &id) == HSR_INVALID_ARGUMENT);

    EXPECT(id == 77);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(mock_train.reserve_calls == 0 && mock_train.restore_calls == 0);
    EXPECT(mock_train.availability_calls == 0);   /* B 不查询余票，只调用 A 扣票 */

    order_destroy(&orders);
    train_destroy(&trains);
}

/* A 的每种扣票错误码都原样透传，临时节点释放且不消耗编号。 */
static void case_reserve_status_passthrough(void)
{
    static const HsrStatus failures[] = {
        HSR_NOT_FOUND, HSR_INVALID_ARGUMENT, HSR_NO_MEMORY,
        HSR_LIMIT_REACHED, HSR_FILE_ERROR, HSR_CONFLICT, HSR_INSUFFICIENT_SEATS
    };
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    OrderResults results;
    ZERO(results);
    size_t i;
    int id = -1;

    case_begin("A 扣票错误码透传：不挂链、不占号、不泄漏临时节点");
    mock_train_reset();
    for (i = 0; i < sizeof failures / sizeof failures[0]; ++i) {
        mock_train.reserve_status = failures[i];
        id = -1;
        EXPECT(order_book(&orders, &trains, &request, &id) == failures[i]);
        EXPECT(id == -1);
        EXPECT(orders.head == NULL && orders.last_id == 0);
        EXPECT(mock_train.reserve_calls == i + 1);
        expect_reserve_trip(&request);
        EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
        EXPECT(results.count == 0);
    }
    EXPECT(mock_train.restore_calls == 0);

    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
    EXPECT(id == 1 && orders.last_id == 1);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 按手机号查单：多个手机号、已退记录、升序、查不到返回空快照。 */
static void case_find_by_phone(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest a = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    TicketRequest b = make_request("13900000000", "G1116", "广州南", "武汉", 3);
    TicketRequest a2 = make_request("13800000000", "G9606", "广州南", "长沙南", 1);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("按手机号查单：有效与已退记录、编号升序、空快照与失败原值");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;

    EXPECT(order_book(&orders, &trains, &a, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &b, &id) == HSR_OK && id == 2);
    EXPECT(order_book(&orders, &trains, &a2, &id) == HSR_OK && id == 3);

    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    EXPECT(results.items[0].id == 1 && results.items[1].id == 3);
    EXPECT(strcmp(results.items[0].request.trip.train_id, "G6154") == 0);
    EXPECT(strcmp(results.items[1].request.trip.train_id, "G9606") == 0);
    EXPECT(results.items[0].refunded == 0 && results.items[1].refunded == 0);

    EXPECT(order_find_by_phone(&orders, b.phone, &results) == HSR_OK);
    EXPECT(results.count == 1 && results.items[0].id == 2);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, 1) == HSR_OK);
    expect_restore_trip(&a);
    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    EXPECT(results.items[0].id == 1 && results.items[0].refunded == 1);
    EXPECT(results.items[1].id == 3 && results.items[1].refunded == 0);

    ZERO(results);
    EXPECT(order_find_by_phone(&orders, "13700000000", &results) == HSR_OK);
    EXPECT(results.count == 0);

    results.count = 42;
    results.items[0].id = 555;
    EXPECT(order_find_by_phone(&orders, "1370000000a", &results) == HSR_INVALID_ARGUMENT);
    EXPECT(results.count == 42 && results.items[0].id == 555);

    order_destroy(&orders);
    train_destroy(&trains);
}

/* 订单条数上限与编号上限：返回 HSR_LIMIT_REACHED 且不再调用 A。 */
static void case_limits(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 1);
    OrderResults results;
    ZERO(results);
    int i;
    int id;

    case_begin("订单上限 100 与 INT_MAX 编号上限，销毁后编号重置");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    for (i = 1; i <= HSR_MAX_ORDERS; ++i) {
        id = 0;
        EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK);
        EXPECT(id == i);
    }
    EXPECT(orders.last_id == HSR_MAX_ORDERS);
    EXPECT(mock_train.reserve_calls == (size_t)HSR_MAX_ORDERS);

    id = -9;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_LIMIT_REACHED);
    EXPECT(id == -9 && orders.last_id == HSR_MAX_ORDERS);
    EXPECT(mock_train.reserve_calls == (size_t)HSR_MAX_ORDERS);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == (size_t)HSR_MAX_ORDERS);
    for (i = 0; i < HSR_MAX_ORDERS; ++i) {
        EXPECT(results.items[i].id == i + 1);
    }

    order_destroy(&orders);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);

    orders.last_id = INT_MAX;   /* 容器字段公开，模拟编号耗尽 */
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    id = -9;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_LIMIT_REACHED);
    EXPECT(id == -9 && mock_train.reserve_calls == 0);
    EXPECT(orders.head == NULL);

    ZERO(orders);
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    order_destroy(&orders);
    train_destroy(&trains);
}

/* 销毁、重复销毁与替身自检。 */
static void case_destroy_and_mock(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest request = make_request("13800000000", "G6154", "广州南", "郴州西", 2);
    Order order;
    ZERO(order);
    OrderResults results;
    ZERO(results);
    int id = 0;

    case_begin("order_destroy 释放并清零；替身仍能记录调用参数");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 2);

    order_destroy(&orders);
    EXPECT(orders.head == NULL && orders.last_id == 0);
    EXPECT(order_find(&orders, 1, &order) == HSR_NOT_FOUND);
    EXPECT(order_find_by_phone(&orders, request.phone, &results) == HSR_OK);
    EXPECT(results.count == 0);
    order_destroy(&orders);
    order_destroy(NULL);

    EXPECT(order_book(&orders, &trains, &request, &id) == HSR_OK && id == 1);
    order_destroy(&orders);

    /* 沿用骨架测试对车次替身自身的检查，确认替身没有写坏。 */
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(train_reserve(&trains, &request.trip, 2) == HSR_OK);
    EXPECT(mock_train.reserve_calls == 1 && mock_train.last_reserve_quantity == 2);
    EXPECT(strcmp(mock_train.last_reserve_trip.train_id, "G6154") == 0);
    EXPECT(train_restore(&trains, &request.trip, 1) == HSR_CONFLICT);
    EXPECT(mock_train.restore_calls == 1 && mock_train.last_restore_quantity == 1);

    train_destroy(&trains);
}

/* 给 C 的联调用例：按手机号筛出有效订单后退票，并复现候补转单的缺票分支。 */
static void case_for_c_ui(void)
{
    TrainStore trains = {0};
    OrderStore orders = {0};
    TicketRequest a = make_request("13800000000", "G6154", "韶关", "郴州西", 16);
    TicketRequest b = make_request("13900000000", "G1116", "广州南", "武汉", 3);
    TicketRequest a2 = make_request("13800000000", "G9606", "广州南", "长沙南", 2);
    OrderResults results;
    ZERO(results);
    Order order;
    ZERO(order);
    int id = 0;
    int chosen = 0;
    size_t i;

    case_begin("C 的菜单用例：按手机号列出有效订单 → 确认编号 → 退票 → 候补转单");
    mock_train_reset();
    mock_train.reserve_status = HSR_OK;
    EXPECT(order_book(&orders, &trains, &a, &id) == HSR_OK && id == 1);
    EXPECT(order_book(&orders, &trains, &b, &id) == HSR_OK && id == 2);
    EXPECT(order_book(&orders, &trains, &a2, &id) == HSR_OK && id == 3);

    /* UI：先列出可退记录，用户只能从列表中确认订单号。 */
    EXPECT(order_find_by_phone(&orders, a.phone, &results) == HSR_OK);
    EXPECT(results.count == 2);
    for (i = 0; i < results.count; ++i) {
        if (!results.items[i].refunded && strcmp(results.items[i].request.phone, a.phone) == 0) {
            chosen = results.items[i].id;
            break;
        }
    }
    EXPECT(chosen == 1);

    mock_train.restore_status = HSR_OK;
    EXPECT(order_refund(&orders, &trains, chosen) == HSR_OK);
    expect_restore_trip(&a);
    EXPECT(order_find(&orders, chosen, &order) == HSR_OK && order.refunded == 1);
    EXPECT(order_refund(&orders, &trains, chosen) == HSR_ALREADY_REFUNDED);
    EXPECT(order_find(&orders, 2, &order) == HSR_OK && order.refunded == 0);

    /* waitlist_process：队首缺票时返回 HSR_INSUFFICIENT_SEATS，C 保留队首。 */
    {
        TicketRequest queued = make_request("13700000000", "G6154", "韶关", "郴州西", 32);
        int order_id = -1;
        mock_train.reserve_status = HSR_INSUFFICIENT_SEATS;
        EXPECT(order_book(&orders, &trains, &queued, &order_id) == HSR_INSUFFICIENT_SEATS);
        EXPECT(order_id == -1 && orders.last_id == 3);
        mock_train.reserve_status = HSR_OK;
        EXPECT(order_book(&orders, &trains, &queued, &order_id) == HSR_OK);
        EXPECT(order_id == 4);
        expect_reserve_trip(&queued);
    }

    order_destroy(&orders);
    train_destroy(&trains);
}

int main(void)
{
    case_book_and_find();
    case_no_seats();
    case_refund_twice();
    case_restore_failure();
    case_invalid_arguments();
    case_reserve_status_passthrough();
    case_find_by_phone();
    case_limits();
    case_destroy_and_mock();
    case_for_c_ui();

    printf("[test_order] %d 个用例，%d 项断言全部通过。\n", case_count, check_count);
    return EXIT_SUCCESS;
}

#会话内订单模块
/*
 * 会话内订单模块：订单单链表、订票、查单、按手机号查单和退票。
 * 节点只由本模块分配和释放，OrderStore 由调用者用 {0} 初始化。
 * Created on 2026-12-15
 * @author: https://github.com/meizhaole
 */
#include "order.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* order.h 中的 struct OrderNode *head 只作前向声明，节点布局由本文件决定。 */
struct OrderNode {
    Order data;
    struct OrderNode *next;
};

/* ---------- 请求合法性校验（不改变公共接口，只在订票和查单时使用） ---------- */

/* 固定 11 位 ASCII 数字，且字符串在 HSR_PHONE_SIZE 字节内结束。 */
static int valid_phone(const char *phone)
{
    size_t i;

    if (phone == NULL) {
        return 0;
    }
    for (i = 0; i < HSR_PHONE_SIZE; ++i) {
        char c = phone[i];
        if (c == '\0') {
            return i == HSR_PHONE_SIZE - 1;
        }
        if (c < '0' || c > '9') {
            return 0;
        }
    }
    return 0;
}

/* 1–15 位 ASCII 大写字母或数字，区分大小写。 */
static int valid_train_id(const char *id)
{
    size_t i;

    if (id == NULL) {
        return 0;
    }
    for (i = 0; i < HSR_TRAIN_ID_SIZE; ++i) {
        char c = id[i];
        if (c == '\0') {
            return i > 0;
        }
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) {
            return 0;
        }
    }
    return 0;
}

/* 站名按字节匹配：1–63 字节，无控制字符、首尾空格和数据分隔符。 */
static int valid_station(const char *name)
{
    const unsigned char *s = (const unsigned char *)name;
    size_t len = 0;
    size_t i;

    if (name == NULL || s[0] == '\0' || s[0] == ' ') {
        return 0;
    }
    while (len < HSR_STATION_SIZE && s[len] != '\0') {
        ++len;
    }
    if (len == 0 || len >= HSR_STATION_SIZE || s[len - 1] == ' ') {
        return 0;
    }
    for (i = 0; i < len; ++i) {
        unsigned char c = s[i];
        if (c < 0x80) {
            if (c < 0x20 || c == 0x7f || strchr("|@;,", c) != NULL) {
                return 0;
            }
        } else {
            size_t extra;
            size_t j;
            if (c >= 0xc2 && c <= 0xdf) {
                extra = 1;
            } else if (c >= 0xe0 && c <= 0xef) {
                extra = 2;
            } else if (c >= 0xf0 && c <= 0xf4) {
                extra = 3;
            } else {
                return 0;
            }
            if (i + extra >= len) {
                return 0;   /* 截断的多字节序列 */
            }
            for (j = 0; j < extra; ++j) {
                if ((s[++i] & 0xc0) != 0x80) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int valid_request(const TicketRequest *request)
{
    if (request == NULL || !valid_phone(request->phone) ||
        !valid_train_id(request->trip.train_id) ||
        !valid_station(request->trip.origin) ||
        !valid_station(request->trip.destination)) {
        return 0;
    }
    if (strcmp(request->trip.origin, request->trip.destination) == 0) {
        return 0;
    }
    return request->quantity >= 1 && request->quantity <= HSR_MAX_SEATS_PER_SEGMENT;
}

/* ---------- 链表内部操作 ---------- */

static size_t order_count(const OrderStore *store)
{
    const struct OrderNode *p;
    size_t n = 0;

    for (p = store->head; p != NULL; p = p->next) {
        ++n;
    }
    return n;
}

/* 尾插：链表始终按订单号升序，查单时可直接顺序复制。 */
static void order_append(OrderStore *store, struct OrderNode *node)
{
    struct OrderNode **tail = &store->head;

    while (*tail != NULL) {
        tail = &(*tail)->next;
    }
    *tail = node;
}

/* 快照按订单号升序；正常链表已有序，这里仍显式排序以防容器被外部改动。 */
static void sort_by_id(Order *items, size_t count)
{
    size_t i;

    for (i = 1; i < count; ++i) {
        Order value = items[i];
        size_t j = i;
        while (j > 0 && items[j - 1].id > value.id) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = value;
    }
}

/* ---------- 公共接口 ---------- */

void order_destroy(OrderStore *store)
{
    if (store == NULL) {
        return;
    }
    while (store->head != NULL) {
        struct OrderNode *next = store->head->next;
        free(store->head);
        store->head = next;
    }
    *store = (OrderStore){0};
}

HsrStatus order_book(OrderStore *store, TrainStore *trains,
                     const TicketRequest *request, int *out_id)
{
    struct OrderNode *node;
    HsrStatus status;

    if (store == NULL || trains == NULL || out_id == NULL || !valid_request(request)) {
        return HSR_INVALID_ARGUMENT;
    }
    if (order_count(store) >= HSR_MAX_ORDERS || store->last_id == INT_MAX) {
        return HSR_LIMIT_REACHED;
    }

    /* 扣票之前完成分配：A 失败时不需要回滚链表，只释放这个临时节点。 */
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
        return status;
    }

    node->data.id = store->last_id + 1;
    order_append(store, node);
    store->last_id = node->data.id;
    *out_id = node->data.id;
    return HSR_OK;
}

HsrStatus order_find(const OrderStore *store, int id, Order *out)
{
    const struct OrderNode *p;

    if (store == NULL || out == NULL || id <= 0) {
        return HSR_INVALID_ARGUMENT;
    }
    for (p = store->head; p != NULL; p = p->next) {
        if (p->data.id == id) {
            *out = p->data;
            return HSR_OK;
        }
    }
    return HSR_NOT_FOUND;   /* 失败时 out 保持原值 */
}

HsrStatus order_find_by_phone(const OrderStore *store, const char *phone,
                              OrderResults *out)
{
    const struct OrderNode *p;
    size_t count = 0;

    if (store == NULL || out == NULL || !valid_phone(phone)) {
        return HSR_INVALID_ARGUMENT;   /* 失败时 out 保持原值 */
    }
    for (p = store->head; p != NULL && count < HSR_MAX_ORDERS; p = p->next) {
        if (strcmp(p->data.request.phone, phone) == 0) {
            out->items[count++] = p->data;
        }
    }
    sort_by_id(out->items, count);
    out->count = count;
    return HSR_OK;
}

HsrStatus order_refund(OrderStore *store, TrainStore *trains, int id)
{
    struct OrderNode *p;
    HsrStatus status;

    if (store == NULL || trains == NULL || id <= 0) {
        return HSR_INVALID_ARGUMENT;
    }
    for (p = store->head; p != NULL; p = p->next) {
        if (p->data.id == id) {
            break;
        }
    }
    if (p == NULL) {
        return HSR_NOT_FOUND;
    }
    if (p->data.refunded) {
        return HSR_ALREADY_REFUNDED;
    }

    /* 席位恢复成功后才改状态：失败时订单仍有效，可再次尝试。 */
    status = train_restore(trains, &p->data.request.trip, p->data.request.quantity);
    if (status != HSR_OK) {
        return status;
    }
    p->data.refunded = 1;
    return HSR_OK;
}

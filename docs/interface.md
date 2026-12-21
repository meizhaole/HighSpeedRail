# 公共接口与数据规范

头文件规定类型和函数签名，本文规定行为。三人共同修改公共约定。当前业务占位返回 `HSR_NOT_IMPLEMENTED`，以下是实现后的验收契约。

## 1. 依赖、内存和会话

- UI 调用 A、B、C，候补调用 A 和 B，订单调用 A。各模块只管理自己的内部节点。
- 调用者用 `{0}` 初始化 `TrainStore`、`OrderStore` 和 `WaitlistQueue`。只有相应模块修改这些容器，`*_destroy` 负责释放内部节点并清零容器。
- 查询快照由调用者提供，内嵌固定数组和 `count`。列表查不到记录时返回 `HSR_OK`，并将 `count` 置零。单条输出及结果结构在失败时保持原值，`waitlist_process` 的计数见下文。
- 单次运行最多加载 32 个车次，新建 100 笔订单，保留 100 条待处理候补。已退订单保留在链表内。达到上限返回 `HSR_LIMIT_REACHED`，列表查询完整返回。
- 订单号和候补号分别用正整数表示，各自从 1 递增，成功后才确认编号。候补出队后释放待处理名额，编号继续递增。编号到 `INT_MAX` 后返回 `HSR_LIMIT_REACHED`。各次运行从初始余票和空订单、空候补开始。

## 2. 数据与错误

车次号为 1–15 个 ASCII 大写字母或数字，区分大小写。站名使用 1–63 字节的 UTF-8 字符串，按字节匹配，避免控制字符、首尾 ASCII 空白和格式分隔符 `|@;,`。手机号固定 11 位 ASCII 数字。张数范围 1–9999。单车次 2–16 站，站名唯一，时刻按当天 `HH:MM` 读取且严格递增，内存用当天分钟整数。

| 状态 | 用法 |
| --- | --- |
| `HSR_OK` | 操作成功。列表可为空，候补本轮可处理 0 条 |
| `HSR_INVALID_ARGUMENT` | 参数无效，例如同站、手机号格式错误、申请量超过区间初始容量 |
| `HSR_NOT_FOUND` | 指定车次、正向区间、订单或候补记录不存在 |
| `HSR_INSUFFICIENT_SEATS` | 区间容量可承载申请，当前余票不足 |
| `HSR_CONFLICT` | 恢复的席位超过某段初始容量，或余票足够时提交候补登记 |
| `HSR_ALREADY_REFUNDED` | 订单已经办理退票 |
| `HSR_FILE_ERROR` | 车次文件打不开、读取失败或格式非法 |
| `HSR_NO_MEMORY` | 节点分配失败 |
| `HSR_LIMIT_REACHED` | 条数或编号达到上限 |
| `HSR_NOT_IMPLEMENTED` | 开发期占位 |

## 3. 车次与余票（A）

唯一业务文件是 `data/trains.txt`。使用无 BOM 的 UTF-8，读 LF 和 CRLF，末行可以无换行。每行正文最多 2045 字节，防止截断；每个相邻分段容量在 0–9999 之间，容量个数等于站点数减一。

```text
TRAINS|1
G6154|广州南@16:35;韶关@17:25;郴州西@17:58;衡阳东@18:33;长沙南@19:13|46,32,28,35
```

- `train_load` 从文件顺序建立车次单链表，接收已初始化的空表。成功后 `remaining_seats` 等于 `initial_seats`。加载失败释放本次已建节点，表仍为空。超过车次条数上限报 `HSR_LIMIT_REACHED`，重复车次、重复站名、逆序时刻、容量缺失等报 `HSR_FILE_ERROR`。
- `train_query` 返回正向且余票满足张数的车次，未排序时遵循文件顺序。`train_sort` 手动按出发时刻或运行时长升序排，同值按车次号排序。运行时长为到达分钟减去出发分钟。
- `train_availability` 返回区间当前余票和初始容量。站点索引 `i < j` 时检查 `[i, j)` 内各段，两种容量分别取各段最小值。同站报参数错误，指定车次逆向或缺站报不存在。
- `train_reserve` 和 `train_restore` 先检查所跨的所有分段，再统一扣减或恢复。任一段失败时各段保持原样。扣减后余票至少为零，恢复后至多等于本段初始容量。

## 4. 订票、查询和退票（B）

- `order_book(store, trains, request, out_id)` 先校验请求和订单上限，再准备节点并调用 A 扣票。扣票失败释放临时节点，席位和订单表保持原样。成功后接入链表、确认编号，通过 `out_id` 返回整数订单号。
- `order_find` 按号查单。`order_find_by_phone` 返回该号的有效和已退订单，按订单号升序。网页可按手机号筛选订单，用户选中有效订单后确认退票。
- `order_refund(store, trains, id)` 找到有效订单 → 恢复对应区间席位 → 成功后标记 `refunded`。重复退票直接返回 `HSR_ALREADY_REFUNDED`，恢复失败时订单仍有效。

## 5. 候补与网页交互（C）

- `waitlist_add(queue, trains, request, out_id)` 检查区间、手机号、数量和队列上限。只接受当前余票不足且不超过初始容量的申请，成功时入队并返回编号。
- `waitlist_find_by_phone` 按队首至队尾返回当前候补。`waitlist_cancel(queue, id)` 按编号摘除节点，队列变空时同时清空头尾。
- `waitlist_process(queue, trains, orders, processed)` 将 `*processed` 置零，从全局队首调用 `order_book`。成单后立即出队并计数，再处理下一条。缺票时保留队首并返回成功。其他错误时保留队首并向上返回错误，已处理数仍有效。
- 网页由 `web/rail.c` 导出 `reserve` 和 `release`。`reserve` 校验请求，按操作类型订票或加入候补。`release` 成功退票或取消候补后调用 `waitlist_process`，返回本轮转单笔数。后续转单错误由 `last_error` 单独返回。每个乘车日使用独立的 WebAssembly 实例。

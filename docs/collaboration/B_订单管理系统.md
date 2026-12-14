# B 订单管理系统

## 1. 项目背景与总体目标

本课设用纯 C 实现高铁票务终端。系统支持车次和区间查询、按时长或出发时间排序、订票、退票、自动候补，以及文本文件持久化。你用订单单链表处理预订、查询和退票。A 提供库存接口，C 藉由你的接口编写菜单和候补。以 [公共接口](../interface.md) 的契约为准。

## 2. 项目目录结构

```text
HighSpeedRail/
├── CMakeLists.txt、README.md
├── include/common.h                  共用
├── data/trains.txt                    A 的车次样例
├── src/
│   ├── train/                         A
│   ├── order/                         B：order.c、order.h、README.md
│   ├── waitlist/、ui/                   C
│   └── main.c                         共用入口
├── tests/
│   ├── test_order.c                   B
│   ├── test_train.c、test_waitlist.c    A/C
│   └── mocks/mock_train.[ch]          B 的 A 接口替身
└── docs/
    ├── interface.md                  共用
    ├── collaboration/                本文位于这里
    └── reports/B模块报告.md            B
```

## 3. 个人任务清单

基础功能

- [ ] 定义订单节点并完成创建、遍历和释放。
- [ ] 校验订票请求，调用 A 扣票并生成唯一订单号。
- [ ] 按订单号查单，按手机号返回清晰的订单列表。
- [ ] 正确复制查询结果并释放快照。

拓展功能

- [ ] 按订单号全退和防重复退票，支持 C 用手机号定位待退订单。
- [ ] 按候补来源查询并支持幂等订票，保证同一候补号只对应一个订单。
- [ ] 加载订单、保存新增与退票状态，保持跨重启编号递增。
- [ ] 启动一次性回放有效订单，处理回放失败与事务回滚。
- [ ] 补齐异常测试、截图和报告，与 A、C 完成真实接口联调。

## 4. 文件职责

- `src/order/order.c` 放私有节点、查找、写文件及事务代码。
- `src/order/order.h` 是 A/C 可见的接口契约，联合变更。
- `src/order/README.md` 简记模块职责及关键实现约定。
- `tests/test_order.c` 放单元用例，使用车次替身记录调用、模拟余票不足和回滚。
- `tests/mocks/mock_train.[ch]` 提供 A 替身，若扩展测试能力需和 C 沟通。
- `docs/reports/B模块报告.md` 记录设计、实测和关键代码。

## 5. 模块接口与调用示例

实现 `order_create/destroy`、`order_load`、`order_replay_active`、`order_book`、`order_find`、`order_find_by_phone`、`order_find_by_waitlist_id`、`order_results_free`、`order_refund`。调用 A 的 `train_reserve`、`train_restore`，有需要时用 `train_availability` 做预检查。外部查单和候补重复检测只依赖快照。

```c
/* 假设 orders 已加载并回放，trains 是对应的车次容器。 */
TicketRequest request = {{"HX101", "青岚", "星湾"}, "13800000000", 1};
Order booked = {0};
HsrStatus status = order_book(orders, trains, &request, NULL,
                              "data/orders.txt", &booked);
if (status == HSR_OK) {
    Order refunded = {0};
    status = order_refund(orders, trains, booked.id, "data/orders.txt", &refunded);
}
/* UI 仅在退票返回 HSR_OK 后发起候补。 */
```

## 6. 开发顺序

1. 建立订单节点、按键查询及快照释放。用小型订单文件验证按序加载与查单。
2. 读取有效和已退订单，追踪所有订单的最大序列。构造最大序列和重复号文件验证边界。
3. 实现基于 A 接口的有效订单回放，用替身检查扣票次序和错误处理。
4. 实现首次购票提交、来源号复用及失败撤销。先让替身返回固定结果，再制造文件切换失败。
5. 实现全退、重复退票和退票失败撤销。
6. 写报告和用例，接入真实 A，验证 C 可按手机号查到有效订单并按具体 ID 退。

## 7. 核心算法设计思路

用遍历查找订单号、手机号或候补来源号。由于节点中字段都是值类型，可以安全构造快照。购票和退票都是“预检查、操作席位、提交文件”的过程。文件未通过时执行对应的反向操作。回放时用临时记录标出已经扣减的订单，发生错误可逆序撤销。

```text
校验请求和当前会话状态
若候补来源命中，同一请求返回原订单，字段不符返回冲突
预分配节点，计算但暂不公布序列
调用 A 扣票
尝试保存含新记录的快照
失败时调用 A 恢复；成功时确认编号并接入链表
```

```mermaid
flowchart TD
    A[校验请求和候补来源] --> B{已有候补订单}
    B -- 是 --> C[比较请求后返回原订单或冲突]
    B -- 否 --> D[预留节点和序列并尝试扣票]
    D --> E{扣票成功}
    E -- 否 --> F[释放临时节点并报告状态]
    E -- 是 --> G{订单快照提交成功}
    G -- 否 --> H[恢复席位并报告保存错误]
    G -- 是 --> I[接入链表并返回订单]
```

## 8. 独立开发方法

`test_order` 链接真实 `order.c` 和 `mock_train.c`。每个用例 `mock_train_reset()`，给 `reserve_status`、`restore_status` 或 `availability_status` 设置预期返回值，最后检查 `reserve_calls`、`restore_calls`、各自的最后区间和数量。给 `reserve_script` 和 `reserve_script_count` 设置两项返回值，可验证回放第二笔失败时是否撤回第一笔。测试文件在 CTest 工作目录单独生成和清理。现有占位断言要随实现逐个换成业务断言。

## 9. 编译与运行

先在终端进入 `HighSpeedRail` 根目录。macOS 使用 Xcode Command Line Tools 和 CMake 3.21 以上。

```bash
cmake -S . -B build
cmake --build build --target test_order
ctest --test-dir build -R '^test_order$' --output-on-failure
```

Windows 使用 Visual Studio 2022 或 Build Tools 的 C++ 桌面开发工具及 CMake 3.21 以上。在 PowerShell 中运行。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug --target test_order
ctest --test-dir build -C Debug -R '^test_order$' --output-on-failure
```

独立测试的工作目录是 `build/test-work/test_order/`，其中有 CMake 复制的 `data/trains.txt`。先编译目标，再用 CTest 运行，测试用的临时文件写入该工作目录。

## 10. 测试方案

| 类别 | 操作 | 预期 |
| --- | --- | --- |
| 正常 | 购买 HX101 青岚→星湾 1 张，用订单号和手机号查询 | 得到同一笔有效订单，扣票一次 |
| 正常 | 重复传相同候补来源和相同请求 | 返回同一订单，扣票仍只发生一次 |
| 正常 | 一笔有效、一笔已退的同手机号订单 | 查询按订单号升序返回两笔；UI 可筛出有效的一笔 |
| 边界 | 代入已退订单后重启，再订票 | 回放跳过已退订单，新号大于文件中的全部订单号 |
| 边界 | 同号连续退票两次 | 首次恢复一次，第二次返回 `HSR_ALREADY_REFUNDED` |
| 边界 | 文件最大号已经到上限 | 新订单返回 `HSR_LIMIT_REACHED`，未调用扣票 |
| 异常 | A 返回余票不足 | 文件和链表不增加，恢复接口不调用 |
| 异常 | 扣票后写入失败、恢复后写入失败 | 分别调用恢复、重新扣票；原订单状态及文件保留 |
| 异常 | 重复来源号或损坏的文件 | 返回格式错误；原空容器未得到部分节点 |
| 异常 | 回放第二条时缺车或余票不足 | 撤销第一条回放，报告状态错误并阻止后续业务 |

## 11. 协作注意事项

日常修改 `src/order/`、`tests/test_order.c` 和自己的报告。需要扩展 `mock_train` 时和 A/C 对好字段。公共类型、错误码或文件格式由全组确认。B 从 A 获得接口行为确认，从 C 获得候补来源号和退票后候补触发的联调记录。订单模块不持有车次节点，退票模块也不调用候补函数。

## 12. Git 协作

从三人共用的基线 `main` 开分支。在提交前运行本模块测试并用 `git diff --cached` 检查暂存范围。运行数据、构建目录和个人配置保持在本地。

```sh
git switch main
git switch -c feature/b-order
git status --short
# 用 git add 加入自己本次修改的具体文件
git diff --cached
git commit -m "feat: 实现订单管理与退票持久化"
```

向集成人交付分支名、最后一次测试命令与结果以及需要协调的接口变化。集成人在集成分支逐个合并，先定位冲突所属模块，再和对应成员核对修改。全体完成模块测试后运行完整 CTest 和联调。共享远程仓库的分支发布按三人约定操作。

## 13. 实验报告

在 [B 报告模板](../reports/B模块报告.md) 写明订单单链表、编号延续、文件切换、启动回放和回滚。配订票、退票或回放流程图，附实际测试输出和关键代码。比较成功、余票不足、文件失败、重启后编号和余票等结果。三份模块材料合为老师要求的 PDF，正文不少于 1500 字，并附程序。

## 14. 最终交付与验收

- [ ] 独立目标 `test_order` 的查单、订票、退票、回放和回滚测试通过。
- [ ] 已退订单不会恢复两次，候补同来源不会扣两次，重启不会重复回放。
- [ ] 文件和内存的可见状态一致，错误路径可以验证。
- [ ] 提交实现、测试和报告，给 C 一份可运行的订单联调用例。

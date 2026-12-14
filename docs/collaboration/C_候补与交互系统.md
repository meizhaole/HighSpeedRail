# C 候补订票系统与交互界面

## 1. 项目背景与总体目标

本课设用纯 C 实现高铁票务终端。系统从文件读取车次，通过站点区间与张数查询车次，支持排序、购票、订单查询、退票和候补。你负责候补链式队列、终端页面与最终整合。A 管库存，B 管订单，菜单按流程调用它们。以 [公共接口](../interface.md) 为准。

## 2. 项目目录结构

```text
HighSpeedRail/
├── CMakeLists.txt、README.md
├── include/common.h                 共用
├── data/trains.txt                   A 的车次样例
├── src/
│   ├── train/、order/                 A/B
│   ├── waitlist/                     C：waitlist.c、waitlist.h、README.md
│   ├── ui/                           C：ui.c、ui.h、README.md
│   └── main.c                        共用入口
├── tests/
│   ├── test_waitlist.c               C
│   ├── test_train.c、test_order.c     A/B
│   ├── smoke.cmake                  骨架验收；联调时和团队改为集成脚本
│   └── mocks/                       C 用 A、B 两个替身
└── docs/
    ├── interface.md                 共用
    ├── collaboration/               本文位于这里
    └── reports/C模块报告.md           C
```

## 3. 个人任务清单

基础功能

- [ ] 维护终端查询、排序、订票、查单、退票入口。
- [ ] 校验整行输入并输出车次、区间、订单和错误状态。
- [ ] 完成启动数据加载及退出释放，联调主程序。

拓展功能

- [ ] 设计链式队列及头尾维护，实现候补登记、手机号查询与编号取消。
- [ ] 按全局 FIFO 尝试转正式订单，队首不足时保留并停止。
- [ ] 由菜单在成功退票或取消候补后触发候补处理。
- [ ] 持久化队列和已发最大序列，重启时恢复队列和未清理的成单记录。
- [ ] 用假输入、替身和真实样例完成独立测试与全链路联调，提交报告。

## 4. 文件职责

- `src/waitlist/waitlist.c` 放节点、队首队尾、查询、登记、取消、持久化及转单。
- `src/waitlist/waitlist.h` 和 `src/ui/ui.h` 是对外接口，签名改动需团队确认。
- `src/ui/ui.c` 串联创建、加载、余票回放、菜单派发、错误报告及销毁。
- `src/waitlist/README.md`、`src/ui/README.md` 简记技术实现和使用入口。
- `tests/test_waitlist.c` 放候补和菜单独立用例，替身位于 `tests/mocks/`。在三模块完成后协商更新 `tests/smoke.cmake` 的占位菜单预期。
- `docs/reports/C模块报告.md` 记录队列、菜单、异常和整体联调。

## 5. 模块接口与调用示例

实现所有 `waitlist_*` 函数及 `ui_run`。候补登记调用 `train_availability`，处理队首调用 `order_book`，取消前用 `order_find_by_waitlist_id` 排查已经成单的记录。UI 还调用 A 的 `train_query`、`train_sort` 和 B 的 `order_find`、`order_find_by_phone`、`order_refund` 等。

```c
/* selected_id 已由用户确认，容器已加载。 */
Order refunded = {0};
HsrStatus refund_status = order_refund(orders, trains, selected_id,
                                       "data/orders.txt", &refunded);
if (refund_status == HSR_OK) {
    size_t processed = 0;
    HsrStatus queue_status = waitlist_process(queue, trains, orders,
                                               "data/waitlist.txt",
                                               "data/orders.txt", &processed);
    /* 分别展示退款结果、已清理条数和候补处理状态。 */
    (void)queue_status;
}
```

## 6. 开发顺序

1. 实现入队、按手机号查询和取消。用一条、两条数据验证队头队尾，取消后再入队。
2. 按文件规则增加加载、安全写入和最大序列校验。读回确认记录顺序和下一编号。
3. 配置 B 替身脚本，让队首依次返回缺票、成功或错误。验证部分处理和失败后保留队首。
4. 用 `FILE *` 输入输出流测试菜单，先串联启动与退出，再增加各业务操作。
5. 合并 A/B 后用同组样例完成订票、候补排队、退票、转单和重启。
6. 将骨架冒烟改成业务冒烟，并收集实际截图和异常结果。

## 7. 核心算法设计思路

入队连接到尾节点，删掉最后一个节点时同时清空首尾指针。扫描总从队首开始。订单已提交之后才提交队列出队，给两文件之间的中断留下可重试的状态。

```text
processed 清零
若队列非空，以队首候补号调用 B 尝试订票
若缺票则保留队首并结束；若有其他错误则报告
若已成单，先保存删除队首后的文件
保存成功再移除内存节点，增加 processed 并继续
```

```mermaid
flowchart TD
    A[退票成功或启动恢复] --> B{队首存在}
    B -- 否 --> C[本轮结束]
    B -- 是 --> D[使用候补来源号尝试生成或找回订单]
    D -- 缺票 --> C
    D -- 其他错误 --> E[保留队首并报告]
    D -- 成功 --> F{提交出队状态成功}
    F -- 否 --> E
    F -- 是 --> G[删除队首并增加处理数]
    G --> B
```

## 8. 独立开发方法

`test_waitlist` 链接真实候补、UI 和 A/B 两个替身。先 reset，再让 `mock_train.availability_status = HSR_OK`、`mock_train.seats = (SeatAvailability){0, 2}` 模拟售罄。可用 `mock_order.book_script` 注入连续状态，再检查 `book_calls` 和 `last_source_waitlist_id`。进入菜单前创建临时数据文件供本测试使用。用 `tmpfile()` 准备菜单输入与接收输出，写完输入后 `rewind`，检查菜单状态和实际文本。替身不会写入订单文件，C 可用它验证是否发起调用。实现完成后把占位断言换成业务断言。

## 9. 编译与运行

先在终端进入 `HighSpeedRail` 根目录。macOS 使用 Xcode Command Line Tools 和 CMake 3.21 以上。

```bash
cmake -S . -B build
cmake --build build --target test_waitlist
ctest --test-dir build -R '^test_waitlist$' --output-on-failure
cmake --build build --target high_speed_rail
./build/high_speed_rail
```

Windows 使用 Visual Studio 2022 或 Build Tools 的 C++ 桌面开发工具及 CMake 3.21 以上。在 PowerShell 中运行。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug --target test_waitlist
ctest --test-dir build -C Debug -R '^test_waitlist$' --output-on-failure
chcp 65001
.\build\Debug\high_speed_rail.exe
```

独立测试的工作目录是 `build/test-work/test_waitlist/`，其中有 CMake 复制的 `data/trains.txt`。先编译目标，再用 CTest 运行，测试用的临时文件写入该工作目录。

Windows 中文终端使用 Windows Terminal，并在启动前设置 UTF-8 代码页。命令说明见 [Microsoft chcp 文档](https://learn.microsoft.com/windows-server/administration/windows-commands/chcp)。

## 10. 测试方案

| 类别 | 操作 | 预期 |
| --- | --- | --- |
| 正常 | HX101 青岚→星湾剩 0、初始 2，登记 2 张 | 编号生成，查询显示队中记录 |
| 正常 | 删除队首、中间、队尾，清空后再次入队 | 顺序正确，首尾一致，累计编号递增 |
| 正常 | HX101 同区间先购两笔各 1 张，再排 2 张和 1 张 | 退第一笔后队首不足且第二条不插队。退第二笔后首条成单，第二条继续等 |
| 边界 | 有足够余票、申请超过区间初始容量、空队列处理 | 依次返回冲突、非法参数、成功且处理 0 条 |
| 边界 | 同一手机号有多笔有效订单，选择其中一笔退 | 仅指定订单退票，候补被调用一次 |
| 异常 | 第一条成功，下一条订票 I/O 错误 | 已处理数为 1，第二条留队，退出本轮并报告 |
| 异常 | B 成单后 C 写文件失败，再次运行 | 对同一候补号重试，沿用已有订单，队首清理且无重复扣票 |
| 异常 | 候补文件格式坏、无效选择、超长行、EOF | 格式错误时启动停止；非法输入可纠正，EOF 正常退出 |

## 11. 协作注意事项

修改 `src/waitlist/`、`src/ui/`、`tests/test_waitlist.c` 和自己的报告。替身的公共配置、`main.c`、CMake 和全局验收脚本涉及多人，先沟通再改。上层由你负责候补触发，跨文件事务需要与 B 用同一候补来源号重试。整合时确认从根目录启动，且 Windows 中文显示、LF/CRLF 和重启行为都实际跑过。

## 12. Git 协作

从三人共用的基线 `main` 开分支。在提交前运行本模块测试并用 `git diff --cached` 检查暂存范围。运行数据、构建目录和个人配置保持在本地。

```sh
git switch main
git switch -c feature/c-waitlist-ui
git status --short
# 用 git add 加入自己本次修改的具体文件
git diff --cached
git commit -m "feat: 实现候补队列与终端交互"
```

向集成人交付分支名、最后一次测试命令与结果以及需要协调的接口变化。集成人在集成分支逐个合并，先定位冲突所属模块，再和对应成员核对修改。全体完成模块测试后运行完整 CTest 和联调。共享远程仓库的分支发布按三人约定操作。

## 13. 实验报告

在 [C 报告模板](../reports/C模块报告.md) 展示链式队列的首尾、严格 FIFO、订单与候补文件的提交先后和菜单流程图。记录退票触发候补、暂不插队、恢复后转单和非法输入的实际输出及关键代码。汇总三个模块，生成老师要求的 PDF，正文不少于 1500 字，并附程序。

## 14. 最终交付与验收

- [ ] `test_waitlist` 通过，链式队列、持久化、重复触发和错误路径均有用例。
- [ ] 正式程序查票、订票、查单、退票、候补登记/查询/取消的菜单可运行。
- [ ] 退票触发候补和跨重启恢复在真实 A/B 上验证，记录 macOS 和 Windows 运行情况。
- [ ] 提交 C 的实现、测试、联调记录和报告，保留可复现的示例步骤。

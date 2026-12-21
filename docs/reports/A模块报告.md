# A 车票信息系统模块实验报告

> 姓名、学号及提交日期由本人填写。验证环境为 Windows 11 和 MinGW GCC 15.2.0。本报告用于三份模块材料汇总，最终 PDF 正文不少于 1500 字，附程序。

## 1. 系统功能与本人职责

A 模块负责加载固定的 [车次样例](../../data/trains.txt)，用单链表保存车次和经停站，提供正向区间查询、按出发时刻或运行时长排序、区间余票查询及库存扣减与恢复。原生接口由 [train.h](../../src/train/train.h) 定义。离线网页版打包同一份车次文件，在浏览器中用网页引擎处理查询及模拟库存。下文的 A 模块实测直接调用 C 接口。

## 2. 数据结构与设计原理

每个链表节点保存一条 `Train` 和后继指针。车次中的站点数组保存站名及从当天零点起算的分钟数。两个分段数组分别保存初始容量和当前余票，索引 `k` 对应第 `k` 站到第 `k + 1` 站。加载时两组数值相同，扣票和恢复只在内存中修改余票数组。查询结果将车次号、时刻、耗时及区间余票复制到调用者的快照中。

出发站下标为 `i`，到达站下标为 `j`。当 `i < j` 时，区间覆盖分段 `[i, j)`，可售张数取这些分段当前余票的最小值。G6154 广州南到郴州西经过初始余票为 46 和 32 的两段，因此最多可订 32 张。

| 操作 | 时间复杂度 |
| --- | --- |
| 加载 | O(L)，L 为文件字节数，按文件顺序尾插车次节点 |
| 查票 | O(N × S)，N 为车次数，S 为每趟车次的最大站点数 |
| 排序 | 最坏 O(M²)，M 为结果车次数，排序只调整查询快照 |
| 单车次余票查询、扣减或恢复 | O(N + S)，先定位车次和站点，再检查相关分段 |

## 3. 算法流程图

### 加载和查询

```mermaid
flowchart TD
    A[读取固定车次文件] --> B[按文件顺序建立车次链表]
    B --> C[查找同时经过出发站和到达站的车次]
    C --> D[按站序和区间余票筛选]
    D --> E[生成查询快照]
    E --> F[按出发时刻或运行时长排序]
```

### 扣减与恢复

```mermaid
flowchart TD
    A[定位车次与正向区间] --> B{所有分段都能完成操作}
    B -->|是| C[统一修改所跨分段的余票]
    B -->|否| D[返回错误并保留原库存]
```

扣票要求每段余票都够，恢复要求每段恢复后都在各自的初始容量内。查询期间只读库存，同一车次的重叠行程共享被覆盖的分段，未覆盖分段的库存保持原值。

## 4. 实现过程

`train_load` 接收经 `{0}` 初始化的容器，加载后由 `train_destroy` 逐个释放节点。查票时遍历链表，通过出发站和到达站的下标判断方向，再检查区间能否满足所需张数。冒泡排序按选定指标升序排列，指标相同则按车次号升序排列。

`train_availability` 分别返回区间的当前余票和初始容量。扣票前检查申请张数及区间库存，恢复前检查各段恢复后的库存上限，通过后才逐段更新。这两项接口为订单流程提供库存操作，订单状态由 B 管理。

## 5. 实验结果与分析

验收使用仓库原有的 10 趟固定车次。下面的结果来自独立的临时验证程序，直接链接 `src/train/train.c`。

| 验收场景 | 实测 |
| --- | --- |
| 广州南到长沙南查 2 张，按出发时刻排序 | G9606、G6154、G1116、G6020 |
| 同一查询改按运行时长排序 | G6154、G9606、G6020、G1116 |
| 长沙南到广州南查 2 张，对 G6154 查询郴州西到韶关的反向区间 | 查票仅返回 G6153，指定 G6154 的反向区间返回 `HSR_NOT_FOUND` |
| G6154 广州南到郴州西扣 32 张，再尝试扣 1 张，最后恢复 32 张 | 区间余票为 32 → 0 → 32。再次扣票返回 `HSR_INSUFFICIENT_SEATS`，郴州西到衡阳东始终为 28 张 |
| 在初始库存上再恢复 1 张 | 返回 `HSR_CONFLICT`，原有余票保持不变 |

G6154 扣减 32 张时，广州南到韶关和韶关到郴州西的分段余票分别从 46、32 变成 14、0。恢复后两段分别回到 46、32，后两段始终保持 28、2。

仓库的 `test_train` 仍是骨架测试。当前第一个失败断言要求 `train_load` 返回 `HSR_NOT_IMPLEMENTED`，而 A 加载固定文件成功时返回 `HSR_OK`。A 原生实测和这一 CTest 结果分别记录。

## 6. 关键代码与程序附录

- [A 模块源码](../../src/train/train.c)及[公共接口](../../src/train/train.h)
- [固定车次文件](../../data/trains.txt)和[接口规范](../interface.md)
- [仓库现有 test_train](../../tests/test_train.c)及 [A 的验收说明](../collaboration/A_车票信息系统.md)
- [离线网页版及构建说明](../../web/README.md)

如需复验报告中的跨段扣还，可将以下内容保存为系统临时目录下的 `a-train-check.c`，从项目根目录编译运行。实验记录中的排序和反向查询也用同样的方式直接调用 A 接口。

```c
#include <assert.h>
#include "train.h"

int main(void)
{
    TrainStore trains = {0};
    Trip trip = {"G6154", "广州南", "郴州西"};
    SeatAvailability seats = {0};

    assert(train_load(&trains, "data/trains.txt") == HSR_OK);
    assert(train_availability(&trains, &trip, &seats) == HSR_OK);
    assert(seats.remaining == 32);
    assert(train_reserve(&trains, &trip, 32) == HSR_OK);
    assert(train_availability(&trains, &trip, &seats) == HSR_OK);
    assert(seats.remaining == 0);
    assert(train_reserve(&trains, &trip, 1) == HSR_INSUFFICIENT_SEATS);
    assert(train_restore(&trains, &trip, 32) == HSR_OK);
    assert(train_restore(&trains, &trip, 1) == HSR_CONFLICT);
    assert(train_availability(&trains, &trip, &seats) == HSR_OK);
    assert(seats.remaining == 32);

    train_destroy(&trains);
    return 0;
}
```

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -Iinclude -Isrc/train "$env:TEMP/a-train-check.c" src/train/train.c -o "$env:TEMP/a-train-check.exe"
& "$env:TEMP/a-train-check.exe"
```

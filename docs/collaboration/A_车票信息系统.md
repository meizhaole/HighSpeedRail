# A 车票信息系统

## 文件与职责

| 文件 | 职责 |
| --- | --- |
| [`src/train/train.c`](../../src/train/train.c) | 车次单链表、文件读取、查票、排序、区间余票 |
| [`tests/test_train.c`](../../tests/test_train.c) | A 模块的独立回归测试入口，直接验证车次和库存接口 |
| [`data/trains.txt`](../../data/trains.txt) | 项目固定车次样例，提供站序、时刻和各分段的初始容量 |

[train.h](../../src/train/train.h) 声明 `train_load`、`train_destroy`、`train_query`、`train_sort`、`train_availability`、`train_reserve` 和 `train_restore`。库存扣减和恢复发生在会话内存中。

**怎么测试**。在项目根目录运行以下命令。系统工具安装方式见 [项目 README](../../README.md)。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_train --config Debug
ctest --test-dir build -C Debug -R '^test_train$' --output-on-failure
```

通过时 CTest 显示 `1/1`。断言失败时，`--output-on-failure` 会打印文件、行号和断言表达式。

## 已实现的功能

- **基础｜加载车次。** 从固定样例读取站序、时刻和分段容量，按文件顺序尾插到单链表。初始余票等于各分段的初始容量。`train_destroy` 逐个释放节点。
- **基础｜查询和排序。** 通过站序判断方向，按购票数量筛选，将结果复制到调用者的数组。按时长或出发时间升序，同值按车次号。调用示例为 `train_query(&store, "广州南", "长沙南", 2, &results)`。
- **创新｜区间余票。** 索引 `[i, j)` 的余票取所跨分段的最小值。先检查整个区间，再统一扣减或恢复。原生订单模块的扣减和恢复接口约定见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[定位正向区间] --> B{各分段均满足条件}
    B -- 是 --> C[逐段更新]
    B -- 否 --> D[返回错误]
```

## 固定样例验收用例

`test_train` 链接 `train.c`，使用 CMake 复制到测试目录的固定样例。库存用例从新加载的车次表开始。

| 用例 | 预期 |
| --- | --- |
| 广州南→长沙南查 2 张 | 按出发时刻为 G9606、G6154、G1116、G6020，按时长为 G6154、G9606、G6020、G1116 |
| 广州南→长沙南改查 3 张 | 仅全程余票为 2 的 G6154 从结果中移除 |
| 长沙南→广州南查 2 张，另对 G6154 查郴州西→韶关的余票 | 前者仅有 G6153，后者返回 `HSR_NOT_FOUND` |
| G6154 广州南→郴州西扣 32 张，尝试再扣 1 张，再恢复 32 张 | 区间余票为 32→0→32，再扣返回 `HSR_INSUFFICIENT_SEATS`，后两段始终为 28、2 |
| 扣票后尝试向广州南→衡阳东恢复 1 张，或恢复原容量后再恢复 1 张 | 返回 `HSR_CONFLICT`，各段余票保持原值 |
| 加载第二条车次的分段数不匹配的临时文件 | 返回 `HSR_FILE_ERROR` 并清空已读车次。随后仍能正常加载固定样例 |

文件读取错误与清理行为见 [公共接口规范](../interface.md#3-车次与余票a)。

## 交付

当前演示入口为 [离线网页](../../web/yuntu-rail.html)。构建脚本读取同一份固定车次文件，网页通过 `web/store.js` 查询和排序，通过 `web/rail.c` 模拟库存。原生 `train.c` 可通过 C 接口单独验收。详见 [网页构建说明](../../web/README.md)。

A 的流程图、复杂度和运行记录见 [A 模块报告](../reports/A模块报告.md)。验收使用上述 CTest 命令。共享头文件和样例改动需全组同意。

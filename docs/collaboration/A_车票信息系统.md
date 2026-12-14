# A 车票信息系统与总体架构

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/train/train.c` | 写车次单链表、文件加载、按区间查票和排序、余票扣减与恢复 |
| `tests/test_train.c` | 把对应的 `HSR_NOT_IMPLEMENTED` 断言换成实际业务用例 |

**要实现或补全的函数**，按 [train.h](../../src/train/train.h) 的签名写。

| 功能 | 函数 |
| --- | --- |
| 管理车次表和查询结果 | `train_create`、`train_destroy`、`train_results_free` |
| 从文件加载车次 | `train_load` |
| 查票和排序 | `train_query`、`train_sort` |
| 查询、扣减和恢复余票 | `train_availability`、`train_reserve`、`train_restore` |

**怎么测试**。在项目根目录执行。`test_train` 只链接车次模块，使用 `data/trains.txt` 的副本，可以独立运行。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_train --config Debug
ctest --test-dir build -C Debug -R '^test_train$' --output-on-failure
```

需要 C11 编译器和 CMake 3.21 或以上。macOS 和 Windows 的配置及正式程序运行方式见 [项目 README](../../README.md)。

## 按这个顺序写

- [ ] **基础｜车次单链表与读文件。** 定义私有节点，按文件顺序挂接车次。先读取到临时链表，整份文件校验成功后再替换原表。销毁时逐个释放节点。
- [ ] **基础｜查票和排序。** 先确认出发站在到达站之前，再按购票张数筛选。调用示例为 `train_query(store, "云桥", "海汀", 2, &matches)`，其中 `store` 已加载、`matches` 已清零。按运行时长或出发时间升序排序，同值按车次号排列。
- [ ] **拓展｜区间余票。** 起终站索引为 `i`、`j` 时，区间 `[i, j)` 的余票取所有经过分段的最小值。扣减和恢复先检查整段，全部通过才逐段更新。详细返回码见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[定位车次与正向区间] --> B{区间存在}
    B -- 否 --> C[返回错误]
    B -- 是 --> D{每段余票或恢复上限均通过}
    D -- 否 --> C
    D -- 是 --> E[逐段更新并返回成功]
```

## 至少测这些用例

用共享样例做正常查询。每个独立的库存用例从新加载的车次表开始。坏文件可在测试工作目录临时生成。

| 用例 | 预期 |
| --- | --- |
| 云桥→海汀查 2 张，按出发时间和运行时长排序 | 按出发时间为 HX101、HX202，按运行时长为 HX202、HX101 |
| 青岚→星湾查 1 张，按出发时间排序 | HX101、HX303、HX202，前两趟同为 08:25，按车次号排列 |
| 海汀→云桥查 2 张，另对 HX101 查询星湾→青岚的余票 | 前者仅有 HX404，后者返回 `HSR_NOT_FOUND` |
| HX101 云桥→星湾扣 2 张，尝试再扣 1 张，最后恢复 2 张 | 区间余票降为 0，再扣返回 `HSR_INSUFFICIENT_SEATS`，恢复后回到 2。星湾→海汀始终为 4 |
| HX101 从初始状态尝试恢复 1 张 | 返回 `HSR_CONFLICT`，覆盖区间的各段余票保持原值 |
| 载入缺段容量、重复站名的文件，另测文件缺失 | 分别报告格式或 I/O 错误，原车次表仍可查询 |

## 交付

用 `feature/a-train` 分支提交实现和测试。共享样例、头文件或错误码如需调整，先和 B、C 对齐。与 B 验证扣票和恢复，与 C 核对查询结果和排序。在 [A 报告模板](../reports/A模块报告.md) 记录流程图、关键代码和实际测试结果。

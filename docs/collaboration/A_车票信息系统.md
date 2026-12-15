# A 车票信息系统

## 开工先看

| 改哪个文件 | 做什么 |
| --- | --- |
| `src/train/train.c` | 车次单链表、文件读取、查票、排序、区间余票 |
| `tests/test_train.c` | 用真实样例替换对应的占位断言 |

按 [train.h](../../src/train/train.h) 实现 `train_load`、`train_destroy`、`train_query`、`train_sort`、`train_availability`、`train_reserve`、`train_restore`。

**怎么测试**。在项目根目录运行以下命令。系统工具安装方式见 [项目 README](../../README.md)。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --target test_train --config Debug
ctest --test-dir build -C Debug -R '^test_train$' --output-on-failure
```

## 按这个顺序写

- [ ] **基础｜加载车次。** 自己定义单链表节点，先在空表加载一个车次，再读完整文件。按文件顺序挂节点，坏文件出现时释放本次已建节点。销毁时逐个释放。
- [ ] **基础｜查询和排序。** 通过站序判断方向，按购票数量筛选，将结果复制到调用者的数组。按时长或出发时间升序，同值按车次号。调用示例为 `train_query(&store, "广州南", "长沙南", 2, &results)`。
- [ ] **创新｜区间余票。** 索引 `[i, j)` 的余票取所跨分段的最小值。先检查整个区间，再统一扣减或恢复。B 直接调用 A 的扣减、恢复接口，C 调用查询、排序和余票查询。详见 [公共接口规范](../interface.md)。

```mermaid
flowchart TD
    A[定位正向区间] --> B{各分段均满足条件}
    B -- 是 --> C[逐段更新]
    B -- 否 --> D[返回错误]
```

## 至少测这些用例

`test_train` 只链接 `train.c`，使用 `data/trains.txt` 副本。测试异常文件时在测试目录准备临时样例，库存用例从新加载的车次表开始。

| 用例 | 预期 |
| --- | --- |
| 广州南→长沙南查 2 张 | 按出发时刻为 G9606、G6154、G1116、G6020，按时长为 G6154、G9606、G6020、G1116 |
| 长沙南→广州南查 2 张，另对 G6154 查郴州西→韶关的余票 | 前者仅有 G6153，后者返回 `HSR_NOT_FOUND` |
| G6154 广州南→郴州西扣 32 张，尝试再扣 1 张，再恢复 32 张 | 区间余票为 32→0→32，再扣失败，郴州西→衡阳东始终为 28 |
| 初始状态恢复席位，或读取坏文件 | 超容量恢复失败且各段不变，坏文件报错且车次表仍为空 |

## 交付

通过 `test_train`，与 B 核对扣票和恢复，与 C 核对查询显示。共享头文件和样例改动需全组同意。将流程图、复杂度、关键代码和实际运行记录填入 [A 报告模板](../reports/A模块报告.md)。

# A 车票信息系统与总体架构

## 1. 项目背景与总体目标

本课设用纯 C 实现高铁票务终端。系统从文本读取车次和经停站，支持区间查询、按时长或出发时间排序、预订、订单查询、退票和候补。订单与候补保存在本地文本中。你交付车次模块，B 和 C 通过你的接口获取车次和操作库存。数据规则以 [公共接口](../interface.md) 为准。

## 2. 项目目录结构

```text
HighSpeedRail/
├── CMakeLists.txt、README.md
├── include/common.h                 共用
├── data/trains.txt                   由 A 维护，改样例前告知 B 和 C
├── src/
│   ├── train/                        A：train.c、train.h、README.md
│   ├── order/、waitlist/、ui/          B/C
│   └── main.c                        共用入口
├── tests/
│   ├── test_train.c                  A
│   ├── test_order.c、test_waitlist.c   B/C
│   └── mocks/                        B/C 独立测试用
└── docs/
    ├── interface.md                 共用
    ├── collaboration/               本文位于这里
    └── reports/A模块报告.md           A
```

## 3. 个人任务清单

基础功能

- [ ] 为车次设计单链表节点，习惯用尾指针保持文件顺序。
- [ ] 读取车次、始发站、中途站、终点站、时刻并检查文件格式。
- [ ] 按出发站、到达站、购票数量筛选车次并生成结果快照。
- [ ] 按运行时长或出发时间排序，覆盖同键顺序、空结果、单记录。
- [ ] 完成节点、查询结果和加载中间状态的释放。

拓展功能

- [ ] 实现每个相邻站段的初始容量、余票及区间余票计算。
- [ ] 实现先校验所有分段再扣减或恢复，并验证重叠区间。
- [ ] 验证错误文件、无效区间、内存不足时的无部分变更行为。
- [ ] 和 B 核对扣票、退票及启动回放所需行为，和 C 核对展示字段。
- [ ] 完成模块测试、算法分析、实测截图和 A 报告。

## 4. 文件职责

- `src/train/train.c` 保存私有节点、文件解析、遍历筛选、排序和库存修改实现。
- `src/train/train.h` 是供 B/C 调用的已定接口，变更需三人确认。
- `src/train/README.md` 简记本模块的编译目标和实现要点。
- `tests/test_train.c` 放 A 的可重复用例，逐步替换对应的占位断言。
- `data/trains.txt` 是共享正常样例。异常样例用测试现场生成。
- `docs/reports/A模块报告.md` 记录设计、实测和关键代码。

## 5. 模块接口与调用示例

实现 `train_create/destroy`、`train_load`、`train_query`、`train_sort`、`train_results_free`、`train_availability`、`train_reserve`、`train_restore`。已有空容器初始化和结果释放可复用。A 无需调用 B/C。B 调用你的库存接口，C 调用查询和排序接口。以下是调用方用法，逐项检查状态。

```c
TrainStore *store = NULL;
TrainResults matches = {0};
HsrStatus status = train_create(&store);
if (status == HSR_OK) {
    status = train_load(store, "data/trains.txt");
}
if (status == HSR_OK) {
    status = train_query(store, "云桥", "海汀", 2, &matches);
}
if (status == HSR_OK) {
    status = train_sort(&matches, TRAIN_SORT_DURATION);
}
/* status 为 HSR_OK 时，matches.items[0..count) 可以读取。 */
train_results_free(&matches);
train_destroy(store);
```

## 6. 开发顺序

1. 定义节点和销毁，先通过空表与多节点释放测试。
2. 先解析一个正常车次，再解析四条。读取发生错误时，原有车次表仍可查询。
3. 用单车次定位起终站，做成可供查询、余票和变更共享的内部逻辑。先验证逆向和同站，再做多车次筛选。
4. 把筛选结果复制到结果数组。验证两种排序，并给同键构造可重复的数据。
5. 增加区间余票、扣减和恢复，逐段比较操作前后的值。
6. 写出测试实测记录，给 B/C 演示用同一组数据查询和扣票。

## 7. 核心算法设计思路

车次单链表逐个比较车次号或站名。区间 `[i, j)` 只包含走过的相邻段。用一次扫描找余票最小值，再在全部校验通过后逐段更新。查询数组可用插入排序，答辩时说明初始文件顺序和排序后同键规则。

```text
匹配指定车次和两个站点，定位 i 和 j
若 i >= j，报告非法或不存在的方向
对 k 从 i 到 j-1，检查余票或恢复上限
全部区段通过后，才对相同区段逐段加减
```

```mermaid
flowchart TD
    A[定位车次与正向区间] --> B{区间存在}
    B -- 否 --> C[返回错误]
    B -- 是 --> D[逐段检查容量和余票]
    D --> E{每段通过}
    E -- 否 --> C
    E -- 是 --> F[逐段更新并返回成功]
```

## 8. 独立开发方法

`test_train` 只链接 `train.c`，A 不依赖其他模块或替身。以真实样例为输入，再按测试用例制作临时文本。实现函数后，把 `test_train.c` 对应的 `HSR_NOT_IMPLEMENTED` 断言换成业务期望。B/C 自己通过 `mock_train.c` 模拟你的接口，请及时同步返回码或快照字段的变更提案。

## 9. 编译与运行

先在终端进入 `HighSpeedRail` 根目录。macOS 使用 Xcode Command Line Tools 和 CMake 3.21 以上。

```bash
cmake -S . -B build
cmake --build build --target test_train
ctest --test-dir build -R '^test_train$' --output-on-failure
```

Windows 使用 Visual Studio 2022 或 Build Tools 的 C++ 桌面开发工具及 CMake 3.21 以上。在 PowerShell 中运行。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug --target test_train
ctest --test-dir build -C Debug -R '^test_train$' --output-on-failure
```

独立测试的工作目录是 `build/test-work/test_train/`，其中有 CMake 复制的 `data/trains.txt`。先编译目标，再用 CTest 运行，测试用的临时文件写入该工作目录。

## 10. 测试方案

以下是预期值，运行后记录实际观测。每项库存测试重新加载车次以获得一致起点。

| 类别 | 操作 | 预期 |
| --- | --- | --- |
| 正常 | 云桥→海汀，2 张，按出发时间 | HX101、HX202 |
| 正常 | 同查询按运行时长 | HX202（60 分钟）、HX101（100 分钟） |
| 正常 | 海汀→云桥，2 张 | 只有 HX404 |
| 正常 | 青岚→星湾，1 张，按出发时间 | HX101、HX303、HX202，前两趟同为 08:25，按车次号排列，HX202 为 08:30 |
| 边界 | HX101 云桥→星湾扣 2 张 | 余票从 2 降为 0，星湾→海汀仍是 4 |
| 边界 | 上条再扣 1、再恢复 2 | 扣减报余票不足，恢复后初始容量重现 |
| 边界 | HX101 星湾→青岚；青岚→青岚 | 分别报告无正向区间、非法参数 |
| 异常 | 恢复量让其中一段超初始容量 | 返回冲突，两段均保持原值 |
| 异常 | 载入缺少容量、重复站名、逆序时刻或缺失文件 | 对应格式或 I/O 错误，原表仍可查询 |
| 异常 | 分配结果数组或建表节点失败 | 返回内存不足，临时节点可释放，原表保留 |

## 11. 协作注意事项

修改 `src/train/`、`tests/test_train.c`、自己的报告即可完成日常开发。样例变更、公共头文件或接口规范需要提前沟通。把 A 的输入校验和库存边界结果交给 B 验证回滚。把查询列、单位和同键排序交给 C 验证显示。你负责维护总体依赖方向，但共享入口由三人协调。

## 12. Git 协作

从三人共用的基线 `main` 开分支。在提交前运行本模块测试并用 `git diff --cached` 检查暂存范围。运行数据、构建目录和个人配置保持在本地。

```sh
git switch main
git switch -c feature/a-train
git status --short
# 用 git add 加入自己本次修改的具体文件
git diff --cached
git commit -m "feat: 实现车次查询与区间余票"
```

向集成人交付分支名、最后一次测试命令与结果以及需要协调的接口变化。集成人在集成分支逐个合并，先定位冲突所属模块，再和对应成员核对修改。全体完成模块测试后运行完整 CTest 和联调。共享远程仓库的分支发布按三人约定操作。

## 13. 实验报告

在 [A 报告模板](../reports/A模块报告.md) 解释车次单链表、站序区间和区间余票。附文件加载、查询排序或扣票流程图，给出复杂度和关键代码。保留正反向查询、两种排序、重叠和非法文件的实际输出截图，说明预期和实测是否一致。三份模块材料合为老师要求的 PDF，正文不少于 1500 字，并附程序。

## 14. 最终交付与验收

- [ ] A 的实现、测试、报告已提交，独立构建 `test_train` 成功。
- [ ] 共享样例和错误样例结果可复现，查询和库存快照符合接口规范。
- [ ] 任意扣减或恢复失败时没有分段改变，节点和结果可释放。
- [ ] 用真实 A 替换替身时，B/C 的调用签名一致。

# 高铁票务管理系统

这是三人合作的数据结构与算法课设，使用 C11、CMake 和 UTF-8 终端。每次启动从 `data/trains.txt` 读取车次并初始化余票，订单和候补只保留在本次运行内，退出时释放。若车次加载接口尚未实现，正式程序只提供菜单预览。可通过 [C 模块独立演示](docs/collaboration/C_候补与交互系统.md) 在模拟区间体验订票、退票及自动候补。

**第一次打开项目**，先找下方自己负责的模块，再打开对应协作文档。文档开头列出了要改的 `.c` 文件、要实现的函数和测试命令。

| 范围 | 内容 |
| --- | --- |
| 基础 | 车次和订单单链表、读车次文件、经停站查询、按时间或时长排序、订票、查单、终端菜单 |
| 创新 | 分区间余票、按订单号或手机号选单退票、候补链式队列、按 FIFO 自动转单 |
| 有余力 | 优化终端展示、补充边界用例或跨平台实测 |

## 目录与分工

```text
HighSpeedRail/
├── CMakeLists.txt
├── include/common.h
├── src/
│   ├── main.c
│   ├── train/                   A：车次、经停站和区间余票
│   ├── order/                   B：订单、订票和退票
│   ├── waitlist/                C：候补队列和自动转单
│   └── ui/                      C：终端菜单和联调
├── data/trains.txt              十趟广州南相关车次样例
├── tests/                       三个成员测试、替身和正式入口冒烟测试
└── docs/
    ├── interface.md             公共接口规范
    ├── collaboration/          成员开发任务
    └── reports/                实验报告模板
```

| 成员 | 协作文档 | 报告模板 |
| --- | --- | --- |
| A | [车票信息系统](docs/collaboration/A_车票信息系统.md) | [A 模块报告](docs/reports/A模块报告.md) |
| B | [订单管理系统](docs/collaboration/B_订单管理系统.md) | [B 模块报告](docs/reports/B模块报告.md) |
| C | [候补与交互系统](docs/collaboration/C_候补与交互系统.md) | [C 模块报告](docs/reports/C模块报告.md) |

接口签名以头文件为准，业务规则见 [公共接口规范](docs/interface.md)。

## 编译、运行和测试

从项目根目录执行。需要 C11 编译器和 CMake 3.21 或以上。macOS 可使用 Xcode Command Line Tools 提供的编译器。

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build -R '^smoke$' --output-on-failure
./build/high_speed_rail
```

Windows 可使用 Visual Studio 2022 的 C++ 桌面开发工具，在 PowerShell 中执行。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
ctest --test-dir build -C Debug -R '^smoke$' --output-on-failure
chcp 65001
.\build\Debug\high_speed_rail.exe
```

默认注册正式程序的 `smoke`，检查菜单、输入校验、退出和只读样例目录。车次加载接通后，`smoke` 还会验证广州南至长沙南的真实查询及发车顺序。成员测试在配置时加入 `-DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON`，各成员按协作文档只编译自己的目标。C 的独立测试使用模拟接口，不代表 A、B 的真实业务已经通过验收。

| 成员目标 | 链接内容 |
| --- | --- |
| `test_train` | 车次模块 |
| `test_order` | 订单模块和车次替身 |
| `test_waitlist` | 候补、UI 和车次、订单替身 |
| `demo_c` | 车次对比、一键候补及菜单 8 统计演示，另由 `test_c_fifo` 回放两次退票 |

## 共享演示

车次、站序和时刻取自公开时刻表的不同日期快照。文件在始发站记录发车时刻，其余各站记录到站时刻。区间初始余票为课设测试设定。参考 [G6154 时刻表](https://www.gaotie.com.cn/checi/G6154.html)、[G1116 时刻表](https://trains.ctrip.com/TrainSchedule/G1116) 和 [港铁广深港短途时刻表](https://www.highspeed.mtr.com.hk/res/pdf/short-haul-train-timetable.pdf)。

- 广州南→长沙南查 2 张，按出发时刻排序为 G9606、G6154、G1116、G6020，按运行时长排序为 G6154、G9606、G6020、G1116。
- G6154 韶关→郴州西先订两单各 16 张，再候补 32 张和 1 张。退第一单后两条都等，退第二单后首条成单，下一条继续等。
- 汇总三份模块的实际测试、算法流程图和程序附录，形成正文不少于 1500 字的课设 PDF。

# 高铁票务管理系统

这是三人合作的数据结构与算法课设，使用 C11 实现候补队列，通过离线网页查询车次、订票、退票和候补。网页将 `data/trains.txt` 中的样例车次随页面打包，按乘车日期维护模拟库存和候补队列。

**第一次打开项目**，先找下方自己负责的模块，再打开对应协作文档。文档开头列出了要改的 `.c` 文件、要实现的函数和测试命令。

| 范围 | 内容 |
| --- | --- |
| 基础 | 车次和订单单链表、读车次文件、经停站查询、按时间或时长排序、订票、查单、网页交互 |
| 创新 | 分区间余票、按订单号或手机号选单退票、候补链式队列、按 FIFO 自动转单 |
| 有余力 | 补充边界用例和跨平台实测 |

## 目录与分工

```text
HighSpeedRail/
├── CMakeLists.txt
├── include/common.h
├── src/
│   ├── train/                   A：车次、经停站和区间余票
│   ├── order/                   B：订单、订票和退票
│   └── waitlist/                C：候补队列和自动转单
├── web/                         C：网页界面、C 适配层与离线演示
├── data/trains.txt              十趟广州南相关车次样例
├── tests/                       成员测试、替身和网页引擎回归测试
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

## 网页运行与答辩

直接打开 [离线购票网页](web/yuntu-rail.html)。访问网页即可完成查票、购票、退票、候补和转单演示。网页采用样例车次和模拟订单。C 的候补队列通过 WebAssembly 运行。查看 [网页构建说明](web/README.md) 和 [C 模块答辩导读](docs/C模块网页版答辩.md)。

## 开发测试

CMake 构建 A、B、C 的模块测试。安装 Node.js 时，CTest 还会运行 `test_web`，用离线页面中嵌入的 WebAssembly 验证退票、取消、候补转单和余票。

```powershell
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
python -B -m unittest discover -s web -p test_build.py -v
```

## 共享演示

车次、站序和时刻取自公开时刻表的不同日期快照。文件在始发站记录发车时刻，其余各站记录到站时刻。区间初始余票为课设测试设定。参考 [G6154 时刻表](https://www.gaotie.com.cn/checi/G6154.html)、[G1116 时刻表](https://trains.ctrip.com/TrainSchedule/G1116) 和 [港铁广深港短途时刻表](https://www.highspeed.mtr.com.hk/res/pdf/short-haul-train-timetable.pdf)。

- 广州南→长沙南查 2 张，按出发时刻排序为 G9606、G6154、G1116、G6020，按运行时长排序为 G6154、G9606、G6020、G1116。
- G6154 韶关→郴州西先订两单各 16 张，再候补 32 张和 1 张。退第一单后两条都等，退第二单后首条成单，下一条继续等。
- 汇总三份模块的实际测试、算法流程图和程序附录，形成正文不少于 1500 字的课设 PDF。

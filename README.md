# 高铁票务管理系统

这是三人合作的数据结构与算法课设。项目实现车次单链表、分段余票、订单单链表和 FIFO 候补链队列，提供可离线操作的查票、购票、退票和候补演示。

- [全组实验报告](docs/reports/高铁票务管理系统实验报告_v1.md)
- [答辩稿与逐步操作](docs/高铁票务管理系统答辩_v1.md)
- [公共接口与数据规范](docs/interface.md)

## 离线运行

下载或克隆 `main`，在浏览器中打开项目目录里的 [web/yuntu-rail.html](web/yuntu-rail.html)。文件已内嵌演示车次、网页资源和 WebAssembly，可直接离线运行。

| 演示 | 操作 | 结果 |
| --- | --- | --- |
| 比较车次 | 查广州南到长沙南 2 张，切换出发时间和运行时长排序，展开 G6154 经停站 | G9606 最早出发，G6154 用时最短 |
| 手动走完整流程 | G6154 广州南到长沙南先买完 2 张，再用另一示例手机号候补 1 张。按手机号查单并退掉原订单 | 候补转为新订单，区间余 1 张。可在候补中心点击「查看订单」 |
| 展示严格 FIFO | 点击右上角「候补演示」，依次退回两笔各 16 张的订单 | 第一次余 16 张，两笔候补继续等。第二次队首转单 32 张，剩一笔等待，转单率 50% |

样例车次取自 [data/trains.txt](data/trains.txt)，初始余票为实验设定。页面按乘车日期管理模拟库存和候补。独立演示使用单独会话，手动操作可通过「体验旅客」→「重置本次模拟」恢复初始状态。需要重新生成离线文件时，可查看[网页构建说明](web/README.md)。

## 模块分工

| 成员 | 模块 | 协作说明 | 分报告 |
| --- | --- | --- | --- |
| A | [车次信息](src/train/)，文件加载、查询排序、区间扣减与恢复 | [A 协作文档](docs/collaboration/A_车票信息系统.md) | [A 模块报告](docs/reports/A模块报告.md) |
| B | [订单系统](src/order/)，订单单链表、查单和退票 | [B 协作文档](docs/collaboration/B_订单管理系统.md) | [B 模块报告 v1](docs/reports/B模块报告_v1.md) · [原报告](docs/reports/B模块报告.md) |
| C | [候补链队列](src/waitlist/)与[离线网页](web/)，严格 FIFO 和交互 | [C 协作文档](docs/collaboration/C_候补与交互系统.md) | [C 模块报告](docs/reports/C模块报告.md) |

原生 A、B、C 模块可以一起编译联调。离线网页通过 `web/rail.c` 维护模拟库存和订单，并将 C 的候补模块编译进 WebAssembly。历史终端的复现步骤见 [B 模块报告第 6 节](docs/reports/B模块报告_v1.md#6-关键代码与程序附录)，网页的退票转单调用顺序见 [C 模块网页版答辩导读](docs/C模块网页版答辩.md)。

## 开发验证

在项目根目录执行。CMake 配置时找到 Node.js 才会注册 `test_web`。启用 C 成员测试需要 C11 编译器。

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON
cmake --build build --config Debug --target test_order test_waitlist
ctest --test-dir build -C Debug -R '^(test_order|test_waitlist|test_web)$' --output-on-failure
python -B -m unittest discover -s web -p test_build.py -v
```

需要跑全量 CTest 时，先执行 `cmake --build build --config Debug`，再运行 `ctest --test-dir build -C Debug --output-on-failure`。目前 `test_train` 仍含旧的占位断言，A 的原生验证结果和单独复验方法见 [A 模块报告](docs/reports/A模块报告.md)。

车次、站序和时刻取自不同日期的公开时刻表快照。数据文件在始发站记录发车时刻，其余各站记录到站时刻。参考 [G6154 时刻表](https://www.gaotie.com.cn/checi/G6154.html)、[G1116 时刻表](https://trains.ctrip.com/TrainSchedule/G1116)和[港铁广深港短途时刻表](https://www.highspeed.mtr.com.hk/res/pdf/short-haul-train-timetable.pdf)。
